"""ModernGL scene preview hosted in a Qt OpenGL widget.

This is a stable Python viewport fallback while the native D3D12 embedding
path is being brought up. It renders the editor's actual SceneDocument actors.
"""
from __future__ import annotations

import math
import pathlib
import struct

from PySide6.QtCore import Qt, Signal
from PySide6.QtGui import QPainter, QColor, QFont, QImage
from PySide6.QtGui import QSurfaceFormat
from PySide6.QtOpenGLWidgets import QOpenGLWidget

try:
    import moderngl
except ImportError:  # show a useful message rather than breaking editor startup
    moderngl = None


_VERTEX_SHADER = """
#version 330
in vec3 in_position;
in vec3 in_color;
in vec2 in_uv;
uniform mat4 u_mvp;
out vec3 v_color;
out vec2 v_uv;
void main() {
    gl_Position = u_mvp * vec4(in_position, 1.0);
    v_color = in_color;
    v_uv = in_uv;
}
"""
_FRAGMENT_SHADER = """
#version 330
in vec3 v_color;
in vec2 v_uv;
uniform vec3 u_tint;
uniform sampler2D u_texture;
uniform bool u_use_texture;
out vec4 frag_color;
void main() {
    vec3 albedo = u_use_texture ? texture(u_texture, v_uv).rgb : vec3(1.0);
    frag_color = vec4(v_color * u_tint * albedo, 1.0);
}
"""


def _identity():
    return [1.0 if r == c else 0.0 for c in range(4) for r in range(4)]


def _mul(a, b):
    # Column-major matrices: result = a * b
    out = [0.0] * 16
    for c in range(4):
        for r in range(4):
            out[c * 4 + r] = sum(a[k * 4 + r] * b[c * 4 + k] for k in range(4))
    return out


def _translation(x, y, z):
    m = _identity()
    m[12], m[13], m[14] = x, y, z
    return m


def _scale(x, y, z):
    m = _identity()
    m[0], m[5], m[10] = x, y, z
    return m


def _rotation_xyz(rx, ry, rz):
    x, y, z = (math.radians(v) for v in (rx, ry, rz))
    cx, sx, cy, sy, cz, sz = math.cos(x), math.sin(x), math.cos(y), math.sin(y), math.cos(z), math.sin(z)
    mx = _identity(); mx[5], mx[6], mx[9], mx[10] = cx, sx, -sx, cx
    my = _identity(); my[0], my[2], my[8], my[10] = cy, -sy, sy, cy
    mz = _identity(); mz[0], mz[1], mz[4], mz[5] = cz, sz, -sz, cz
    return _mul(_mul(mz, my), mx)


def _perspective(fov, aspect, near, far):
    f = 1.0 / math.tan(fov / 2.0)
    m = [0.0] * 16
    m[0] = f / max(aspect, 0.001)
    m[5] = f
    m[10] = (far + near) / (near - far)
    m[11] = -1.0
    m[14] = (2.0 * far * near) / (near - far)
    return m


def _look_at(eye, target, up=(0.0, 1.0, 0.0)):
    def norm(v):
        n = math.sqrt(sum(a*a for a in v)) or 1.0
        return tuple(a/n for a in v)
    def cross(a, b):
        return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
    f = norm(tuple(target[i]-eye[i] for i in range(3)))
    s = norm(cross(f, up))
    u = cross(s, f)
    # Column-major storage
    return [
        s[0], u[0], -f[0], 0,
        s[1], u[1], -f[1], 0,
        s[2], u[2], -f[2], 0,
        -sum(s[i]*eye[i] for i in range(3)),
        -sum(u[i]*eye[i] for i in range(3)),
        sum(f[i]*eye[i] for i in range(3)), 1,
    ]


def _cube_vertices():
    # Six independently colored faces, two triangles each.
    faces = [
        ((1,0,0), [(1,-1,-1),(1,1,-1),(1,1,1),(1,-1,1)]),
        ((0.78,0.25,0.22), [(-1,-1,1),(-1,1,1),(-1,1,-1),(-1,-1,-1)]),
        ((0.35,0.72,0.42), [(-1,1,-1),(-1,1,1),(1,1,1),(1,1,-1)]),
        ((0.28,0.55,0.32), [(-1,-1,1),(-1,-1,-1),(1,-1,-1),(1,-1,1)]),
        ((0.38,0.62,0.92), [(1,-1,1),(1,1,1),(-1,1,1),(-1,-1,1)]),
        ((0.25,0.42,0.72), [(-1,-1,-1),(-1,1,-1),(1,1,-1),(1,-1,-1)]),
    ]
    data = []
    uv = [(0,0), (0,1), (1,1), (1,0)]
    for color, q in faces:
        for idx in (0,1,2,0,2,3):
            data.extend((*q[idx], *color, *uv[idx]))
    return struct.pack(f"{len(data)}f", *data)


def _grid_vertices(extent=12, step=1):
    data = []
    def vertex(x, y, z, color):
        data.extend((x, y, z, *color, 0.0, 0.0))
    for n in range(-extent, extent + 1, step):
        c = (0.23, 0.27, 0.32) if n else (0.42, 0.48, 0.56)
        vertex(-extent, 0, n, c); vertex(extent, 0, n, c)
        vertex(n, 0, -extent, c); vertex(n, 0, extent, c)
    red=(0.85,0.25,0.25); blue=(0.25,0.45,0.95)
    vertex(-extent,0,0,red); vertex(extent,0,0,red)
    vertex(0,0,-extent,blue); vertex(0,0,extent,blue)
    return struct.pack(f"{len(data)}f", *data)


class EditorViewport(QOpenGLWidget):
    objectPicked = Signal(str)
    cameraChanged = Signal()
    runtimeError = Signal(str)

    def __init__(self, scene, parent=None):
        super().__init__(parent)
        # Request a context capable of compiling the GLSL 330 shaders.
        fmt = QSurfaceFormat()
        fmt.setRenderableType(QSurfaceFormat.RenderableType.OpenGL)
        fmt.setVersion(3, 3)
        fmt.setProfile(QSurfaceFormat.OpenGLContextProfile.CoreProfile)
        fmt.setDepthBufferSize(24)
        fmt.setStencilBufferSize(8)
        self.setFormat(fmt)
        self.scene = scene
        self.selected_id = None
        self.show_grid = True
        self.show_axes = True
        self.show_bounds = True
        self._ctx = self._program = self._cube_vao = self._grid_vao = None
        self._cube_buffer = self._grid_buffer = None
        self._texture_cache = {}
        self._mesh_cache = {}
        self._primitive_cache = {}
        self._error = "" if moderngl else "ModernGL is missing. Install with: python -m pip install moderngl"
        self._initialized = False
        self.setMinimumSize(500, 360)
        self.setFocusPolicy(Qt.FocusPolicy.StrongFocus)

    def initializeGL(self):
        if moderngl is None:
            return
        try:
            # QOpenGLWidget owns the native context. Explicitly make it current
            # before wrapping it with ModernGL; never create a second context.
            self.makeCurrent()
            qt_context = self.context()
            if qt_context is None or not qt_context.isValid():
                raise RuntimeError("Qt did not create a valid OpenGL context")
            actual = qt_context.format()
            if (actual.majorVersion(), actual.minorVersion()) < (3, 3):
                raise RuntimeError(
                    f"OpenGL 3.3 Core required; Qt created "
                    f"{actual.majorVersion()}.{actual.minorVersion()} "
                    f"(profile={actual.profile()})"
                )
            self._ctx = moderngl.create_context(standalone=False, require=330)
            self._ctx.enable(moderngl.DEPTH_TEST)
            self._program = self._ctx.program(vertex_shader=_VERTEX_SHADER, fragment_shader=_FRAGMENT_SHADER)
            self._cube_buffer = self._ctx.buffer(_cube_vertices())
            self._cube_vao = self._ctx.vertex_array(
                self._program, [(self._cube_buffer, "3f 3f 2f", "in_position", "in_color", "in_uv")])
            self._grid_buffer = self._ctx.buffer(_grid_vertices())
            self._grid_vao = self._ctx.vertex_array(
                self._program, [(self._grid_buffer, "3f 3f 2f", "in_position", "in_color", "in_uv")])
            self._program["u_texture"].value = 0
            self._initialized = True
            self._error = ""
        except Exception as exc:
            qt_context = self.context()
            fmt = qt_context.format() if qt_context else None
            gl_version = f"{fmt.majorVersion()}.{fmt.minorVersion()}" if fmt else "unavailable"
            self._error = (
                f"ModernGL initialization failed: {exc}\\n"
                f"Qt OpenGL context: {gl_version}\\n"
                "Required: OpenGL 3.3 Core"
            )
            self.runtimeError.emit(self._error)
            self.update()

    def paintGL(self):
        if not self._initialized:
            return
        try:
            self._ctx.viewport = (0, 0, max(1, self.width()), max(1, self.height()))
            self._ctx.clear(0.075, 0.09, 0.115, 1.0, depth=1.0)
            aspect = max(1, self.width()) / max(1, self.height())
            projection = _perspective(math.radians(45), aspect, 0.1, 250.0)
            view = _look_at((8.5, 7.0, -11.5), (0, 0.8, 0))
            vp = _mul(projection, view)
            if self.show_grid:
                self._program["u_mvp"].write(struct.pack("16f", *vp))
                self._program["u_tint"].value = (1.0, 1.0, 1.0)
                self._program["u_use_texture"].value = False
                self._grid_vao.render(mode=moderngl.LINES)
            for obj in getattr(self.scene, "objects", []):
                if not getattr(obj, "visible", True):
                    continue
                pos = getattr(obj, "position", (0,0,0))
                rot = getattr(obj, "rotation", (0,0,0))
                scl = getattr(obj, "scale", (1,1,1))
                # Camera/light icons are deliberately smaller than mesh actors.
                factor = 0.42 if obj.kind in ("Camera", "DirectionalLight", "PointLight", "SpotLight") else 1.0
                model = _mul(_translation(*pos), _mul(_rotation_xyz(*rot), _scale(*(v*factor for v in scl))))
                mvp = _mul(vp, model)
                self._program["u_mvp"].write(struct.pack("16f", *mvp))
                color = str(getattr(obj, "material", {}).get("base_color", "#8aa4c8"))
                try:
                    tint = tuple(int(color.lstrip("#")[i:i+2], 16) / 255.0 for i in (0, 2, 4))
                except (ValueError, IndexError):
                    tint = (0.54, 0.64, 0.78)
                self._program["u_tint"].value = tint
                texture_path = str(getattr(obj, "material", {}).get("texture", "") or "")
                texture = self._load_texture(texture_path) if texture_path else None
                self._program["u_use_texture"].value = texture is not None
                if texture is not None:
                    texture.use(location=0)
                mesh_path = str(getattr(obj, "mesh", "") or "")
                if mesh_path.startswith("builtin://"):
                    primitive = self._load_primitive(mesh_path.split("://", 1)[1])
                    primitive[0].render(mode=moderngl.TRIANGLES, vertices=primitive[1])
                else:
                    mesh = self._load_obj(mesh_path) if pathlib.Path(mesh_path).suffix.lower() == ".obj" else None
                    if mesh is not None:
                        mesh[0].render(mode=moderngl.TRIANGLES, vertices=mesh[1])
                    else:
                        self._cube_vao.render(mode=moderngl.TRIANGLES)
        except Exception as exc:
            self._error = f"Viewport rendering error: {exc}"
            self.runtimeError.emit(self._error)
            self._initialized = False

    def _load_primitive(self, kind):
        key = kind.casefold()
        if key in self._primitive_cache:
            return self._primitive_cache[key]
        data = []
        def tri(a, b, c, uvs=((0,0),(1,0),(0.5,1))):
            for point, uv in zip((a,b,c), uvs):
                data.extend((*point, 1.0, 1.0, 1.0, *uv))
        if key == "plane":
            tri((-1,0,-1),(1,0,-1),(1,0,1),((0,0),(1,0),(1,1)))
            tri((-1,0,-1),(1,0,1),(-1,0,1),((0,0),(1,1),(0,1)))
        elif key in ("sphere", "cylinder", "cone"):
            segments = 32
            rings = 16 if key == "sphere" else 1
            for j in range(rings):
                v0 = j / rings
                v1 = (j + 1) / rings
                for i in range(segments):
                    u0, u1 = i / segments, (i + 1) / segments
                    a0, a1 = u0 * math.tau, u1 * math.tau
                    if key == "sphere":
                        def sph(u, v):
                            lat = (v - 0.5) * math.pi
                            return (math.cos(lat)*math.cos(u), math.sin(lat), math.cos(lat)*math.sin(u))
                        p00,p10,p11,p01=sph(a0,v0),sph(a1,v0),sph(a1,v1),sph(a0,v1)
                        tri(p00,p10,p11,((u0,v0),(u1,v0),(u1,v1)))
                        tri(p00,p11,p01,((u0,v0),(u1,v1),(u0,v1)))
                    else:
                        def ring(u, y, radius):
                            return (radius*math.cos(u), y, radius*math.sin(u))
                        if key == "cylinder":
                            b0,b1,t1,t0=ring(a0,-1,1),ring(a1,-1,1),ring(a1,1,1),ring(a0,1,1)
                        else:
                            b0,b1,t1,t0=ring(a0,-1,1),ring(a1,-1,1),(0,1,0),(0,1,0)
                        tri(b0,b1,t1,((u0,0),(u1,0),(u1,1)))
                        if key == "cylinder":
                            tri(b0,t1,t0,((u0,0),(u1,1),(u0,1)))
                            tri((0,1,0),t0,t1,((0.5,0.5),(0.5+0.5*math.cos(a0),0.5+0.5*math.sin(a0)),(0.5+0.5*math.cos(a1),0.5+0.5*math.sin(a1))))
                        center=(0,-1,0)
                        tri(center,b1,b0,((0.5,0.5),(0.5+0.5*math.cos(a1),0.5+0.5*math.sin(a1)),(0.5+0.5*math.cos(a0),0.5+0.5*math.sin(a0))))
        else:
            return (self._cube_vao, 36)
        packed = struct.pack(f"{len(data)}f", *data)
        buffer = self._ctx.buffer(packed)
        vao = self._ctx.vertex_array(self._program, [(buffer,"3f 3f 2f","in_position","in_color","in_uv")])
        result=(vao,len(data)//8,buffer)
        self._primitive_cache[key]=result
        return result

    def _load_obj(self, filename):
        path = pathlib.Path(filename).expanduser()
        if not path.is_file():
            return None
        key = str(path.resolve())
        if key in self._mesh_cache:
            return self._mesh_cache[key]
        positions = []
        texcoords = []
        packed = []
        try:
            for raw_line in path.read_text(encoding="utf-8", errors="replace").splitlines():
                line = raw_line.partition("#")[0].strip()
                if not line:
                    continue
                fields = line.split()
                if fields[0] == "v" and len(fields) >= 4:
                    positions.append(tuple(float(v) for v in fields[1:4]))
                elif fields[0] == "vt" and len(fields) >= 3:
                    texcoords.append(tuple(float(v) for v in fields[1:3]))
                elif fields[0] == "f" and len(fields) >= 4:
                    corners = []
                    for token in fields[1:]:
                        parts = token.split("/")
                        vi = int(parts[0])
                        vi = vi - 1 if vi > 0 else len(positions) + vi
                        ti = int(parts[1]) if len(parts) > 1 and parts[1] else 0
                        ti = ti - 1 if ti > 0 else (len(texcoords) + ti if ti < 0 else -1)
                        if vi < 0 or vi >= len(positions):
                            raise ValueError("OBJ face references an invalid vertex")
                        uv = texcoords[ti] if 0 <= ti < len(texcoords) else (0.0, 0.0)
                        corners.append((*positions[vi], 1.0, 1.0, 1.0, *uv))
                    for i in range(1, len(corners) - 1):
                        packed.extend(corners[0]); packed.extend(corners[i]); packed.extend(corners[i + 1])
            if not packed:
                return None
            data = struct.pack(f"{len(packed)}f", *packed)
            buffer = self._ctx.buffer(data)
            vao = self._ctx.vertex_array(
                self._program, [(buffer, "3f 3f 2f", "in_position", "in_color", "in_uv")])
            result = (vao, len(packed) // 8)
            self._mesh_cache[key] = result
            return result
        except Exception:
            return None

    def _load_texture(self, filename):
        path = pathlib.Path(filename).expanduser()
        if not path.is_file() or self._ctx is None:
            return None
        key = str(path.resolve())
        if key in self._texture_cache:
            return self._texture_cache[key]
        try:
            image = QImage(key)
            if image.isNull():
                return None
            image = image.mirrored(False, True).convertToFormat(QImage.Format.Format_RGBA8888)
            raw = image.bits().tobytes()
            texture = self._ctx.texture((image.width(), image.height()), 4, raw, alignment=1)
            texture.repeat_x = True
            texture.repeat_y = True
            self._texture_cache[key] = texture
            return texture
        except Exception:
            return None

    def set_scene(self, scene):
        self.scene = scene
        self.update()

    def set_selection(self, object_id):
        self.selected_id = object_id
        self.update()

    def reset_camera(self):
        self.setFocus()
        self.cameraChanged.emit()
        self.update()

    def set_camera_view(self, view):
        self.setFocus()
        self.cameraChanged.emit()
        self.update()

    def paintEvent(self, event):
        super().paintEvent(event)
        if not self._error and self._initialized:
            return
        painter = QPainter(self)
        painter.fillRect(self.rect(), QColor("#151c24"))
        painter.setPen(QColor("#e2e8ef"))
        painter.setFont(QFont("Segoe UI", 11, QFont.Weight.DemiBold))
        painter.drawText(self.rect().adjusted(24,24,-24,-24),
            Qt.AlignmentFlag.AlignCenter | Qt.TextFlag.TextWordWrap,
            "FX3 ModernGL Scene View\n\n" + self._error)
        painter.end()

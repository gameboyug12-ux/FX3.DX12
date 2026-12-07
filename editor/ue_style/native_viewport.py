"""ModernGL scene preview hosted in a Qt OpenGL widget.

This is a stable Python viewport fallback while the native D3D12 embedding
path is being brought up. It renders the editor's actual SceneDocument actors.
"""
from __future__ import annotations

import math
import struct

from PySide6.QtCore import Qt, Signal
from PySide6.QtGui import QPainter, QColor, QFont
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
uniform mat4 u_mvp;
out vec3 v_color;
void main() {
    gl_Position = u_mvp * vec4(in_position, 1.0);
    v_color = in_color;
}
"""
_FRAGMENT_SHADER = """
#version 330
in vec3 v_color;
out vec4 frag_color;
void main() { frag_color = vec4(v_color, 1.0); }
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
    for color, q in faces:
        for idx in (0,1,2,0,2,3):
            data.extend((*q[idx], *color))
    return struct.pack(f"{len(data)}f", *data)


def _grid_vertices(extent=12, step=1):
    data = []
    for n in range(-extent, extent + 1, step):
        c = (0.23, 0.27, 0.32) if n else (0.42, 0.48, 0.56)
        data.extend((-extent, 0, n, *c, extent, 0, n, *c))
        data.extend((n, 0, -extent, *c, n, 0, extent, *c))
    # RGB axis guides
    data.extend((-extent,0,0,0.85,0.25,0.25, extent,0,0,0.85,0.25,0.25))
    data.extend((0,0,-extent,0.25,0.45,0.95, 0,0,extent,0.25,0.45,0.95))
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
            self._ctx = moderngl.create_context(require=330)
            self._ctx.enable(moderngl.DEPTH_TEST)
            self._program = self._ctx.program(vertex_shader=_VERTEX_SHADER, fragment_shader=_FRAGMENT_SHADER)
            self._cube_buffer = self._ctx.buffer(_cube_vertices())
            self._cube_vao = self._ctx.vertex_array(self._program, [(self._cube_buffer, "3f 3f", "in_position", "in_color")])
            self._grid_buffer = self._ctx.buffer(_grid_vertices())
            self._grid_vao = self._ctx.vertex_array(self._program, [(self._grid_buffer, "3f 3f", "in_position", "in_color")])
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
                self._cube_vao.render(mode=moderngl.TRIANGLES)
        except Exception as exc:
            self._error = f"Viewport rendering error: {exc}"
            self.runtimeError.emit(self._error)
            self._initialized = False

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

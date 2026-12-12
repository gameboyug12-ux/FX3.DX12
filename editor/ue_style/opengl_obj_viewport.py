"""Compatibility-profile OpenGL viewport for previewing Wavefront OBJ geometry with PyOpenGL."""
from __future__ import annotations

import math

from PySide6.QtCore import Qt
from PySide6.QtGui import QSurfaceFormat
from PySide6.QtOpenGLWidgets import QOpenGLWidget
from PySide6.QtWidgets import QDialog, QVBoxLayout, QLabel

try:
    from OpenGL.GL import (
        glBegin, glEnd, glVertex3f, glNormal3f, glColor3f, glClearColor,
        glClear, glEnable, glDisable, glDepthFunc, glViewport, glMatrixMode,
        glLoadIdentity, glLightfv, glShadeModel, glPolygonMode, glLineWidth,
        glTranslatef, glRotatef, glScalef, glPushMatrix, glPopMatrix,
        glColorMaterial, glMaterialfv, glMaterialf, glVertexPointer,
        glDrawArrays, glFlush, glHint, glGetError,
        GL_LINES, GL_TRIANGLES, GL_QUADS, GL_COLOR_BUFFER_BIT, GL_DEPTH_BUFFER_BIT,
        GL_DEPTH_TEST, GL_LEQUAL, GL_PROJECTION, GL_MODELVIEW, GL_LIGHTING,
        GL_LIGHT0, GL_COLOR_MATERIAL, GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE,
        GL_AMBIENT, GL_DIFFUSE, GL_POSITION, GL_SMOOTH, GL_LINE, GL_FILL,
        GL_POLYGON, GL_NORMALIZE, GL_CULL_FACE, GL_BACK, GL_NICEST,
    )
    from OpenGL.GLU import gluPerspective
    _GL_AVAILABLE = True
except ImportError:
    _GL_AVAILABLE = False


def parse_obj(source: str):
    """Parse OBJ vertices/faces, triangulating polygon faces and honoring negative indices."""
    vertices = []
    triangles = []
    for line_number, raw in enumerate(source.splitlines(), 1):
        line = raw.partition("#")[0].strip()
        if not line:
            continue
        parts = line.split()
        if parts[0] == "v" and len(parts) >= 4:
            vertices.append(tuple(float(x) for x in parts[1:4]))
        elif parts[0] == "f" and len(parts) >= 4:
            face = []
            for token in parts[1:]:
                index = int(token.split("/", 1)[0])
                index = index - 1 if index > 0 else len(vertices) + index
                if index < 0 or index >= len(vertices):
                    raise ValueError(f"Line {line_number}: vertex index out of range ({token})")
                face.append(index)
            for i in range(1, len(face) - 1):
                triangles.append((face[0], face[i], face[i + 1]))
    if not vertices or not triangles:
        raise ValueError("OBJ needs at least one vertex and one face.")
    # Center geometry and normalize its largest extent for comfortable preview framing.
    mins = [min(v[i] for v in vertices) for i in range(3)]
    maxs = [max(v[i] for v in vertices) for i in range(3)]
    center = [(mins[i] + maxs[i]) * 0.5 for i in range(3)]
    extent = max(maxs[i] - mins[i] for i in range(3)) or 1.0
    normalized = [tuple((v[i] - center[i]) * (2.0 / extent) for i in range(3)) for v in vertices]
    return normalized, triangles


class PyOpenGLObjViewport(QOpenGLWidget):
    """Orbit/pan/zoom OBJ viewer using legacy OpenGL fixed-function rendering."""
    def __init__(self, source: str, parent=None):
        fmt = QSurfaceFormat()
        fmt.setRenderableType(QSurfaceFormat.RenderableType.OpenGL)
        fmt.setVersion(2, 1)
        fmt.setProfile(QSurfaceFormat.OpenGLContextProfile.CompatibilityProfile)
        fmt.setDepthBufferSize(24)
        fmt.setSamples(4)
        self.setFormat(fmt) if hasattr(self, "setFormat") else None
        super().__init__(parent)
        self.vertices, self.triangles = parse_obj(source)
        self.yaw, self.pitch, self.distance = 35.0, 25.0, 4.5
        self.pan_x = self.pan_y = 0.0
        self._last_pos = None
        self.wireframe = False
        self.setMinimumSize(640, 480)
        self.setFocusPolicy(Qt.FocusPolicy.StrongFocus)

    def initializeGL(self):
        if not _GL_AVAILABLE:
            return
        glClearColor(0.09, 0.105, 0.125, 1.0)
        glEnable(GL_DEPTH_TEST)
        glDepthFunc(GL_LEQUAL)
        glEnable(GL_LIGHTING)
        glEnable(GL_LIGHT0)
        glEnable(GL_COLOR_MATERIAL)
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE)
        glEnable(GL_NORMALIZE)
        glShadeModel(GL_SMOOTH)
        glLightfv(GL_LIGHT0, GL_POSITION, (4.0, 6.0, 8.0, 1.0))
        glLightfv(GL_LIGHT0, GL_AMBIENT, (0.22, 0.22, 0.22, 1.0))
        glLightfv(GL_LIGHT0, GL_DIFFUSE, (0.85, 0.85, 0.85, 1.0))

    def resizeGL(self, width, height):
        if not _GL_AVAILABLE:
            return
        glViewport(0, 0, max(1, width), max(1, height))
        glMatrixMode(GL_PROJECTION)
        glLoadIdentity()
        gluPerspective(45.0, max(1, width) / max(1, height), 0.05, 100.0)
        glMatrixMode(GL_MODELVIEW)

    def paintGL(self):
        if not _GL_AVAILABLE:
            return
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)
        glMatrixMode(GL_MODELVIEW)
        glLoadIdentity()
        glTranslatef(self.pan_x, self.pan_y, -self.distance)
        glRotatef(self.pitch, 1.0, 0.0, 0.0)
        glRotatef(self.yaw, 0.0, 1.0, 0.0)
        glColor3f(0.68, 0.76, 0.88)
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE if self.wireframe else GL_FILL)
        glLineWidth(1.0)
        glBegin(GL_TRIANGLES)
        for tri in self.triangles:
            a, b, c = (self.vertices[i] for i in tri)
            ab = tuple(b[k] - a[k] for k in range(3))
            ac = tuple(c[k] - a[k] for k in range(3))
            n = (ab[1]*ac[2]-ab[2]*ac[1], ab[2]*ac[0]-ab[0]*ac[2], ab[0]*ac[1]-ab[1]*ac[0])
            length = math.sqrt(sum(v*v for v in n)) or 1.0
            glNormal3f(*(v / length for v in n))
            glVertex3f(*a); glVertex3f(*b); glVertex3f(*c)
        glEnd()
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL)
        glFlush()

    def mousePressEvent(self, event):
        self._last_pos = event.position().toPoint()

    def mouseMoveEvent(self, event):
        if self._last_pos is None:
            return
        p = event.position().toPoint()
        dx, dy = p.x() - self._last_pos.x(), p.y() - self._last_pos.y()
        if event.buttons() & Qt.MouseButton.LeftButton:
            self.yaw += dx * 0.65
            self.pitch = max(-89.0, min(89.0, self.pitch + dy * 0.65))
        elif event.buttons() & Qt.MouseButton.RightButton:
            scale = self.distance * 0.002
            self.pan_x += dx * scale
            self.pan_y -= dy * scale
        self._last_pos = p
        self.update()

    def mouseReleaseEvent(self, event):
        self._last_pos = None

    def wheelEvent(self, event):
        self.distance = max(0.6, min(40.0, self.distance * (0.88 if event.angleDelta().y() > 0 else 1.14)))
        self.update()

    def keyPressEvent(self, event):
        if event.key() == Qt.Key.Key_W:
            self.wireframe = not self.wireframe
            self.update()
        elif event.key() == Qt.Key.Key_R:
            self.yaw, self.pitch, self.distance = 35.0, 25.0, 4.5
            self.pan_x = self.pan_y = 0.0
            self.update()
        else:
            super().keyPressEvent(event)


class ObjViewportDialog(QDialog):
    def __init__(self, source: str, parent=None):
        super().__init__(parent)
        self.setWindowTitle("FX3 OBJ Viewport — PyOpenGL")
        self.resize(900, 680)
        layout = QVBoxLayout(self)
        if not _GL_AVAILABLE:
            layout.addWidget(QLabel("PyOpenGL is not installed. Run: pip install PyOpenGL PyOpenGL-accelerate"))
            return
        layout.addWidget(QLabel("Left drag: orbit | Right drag: pan | Wheel: zoom | W: wireframe | R: reset"))
        self.viewport = PyOpenGLObjViewport(source, self)
        layout.addWidget(self.viewport, 1)

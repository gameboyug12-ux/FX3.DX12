"""Interactive editor viewport mock-up with grid, projected actors and camera navigation.

This widget is an editor visualization only. It is deliberately not advertised as
an FX3 Direct3D 12 render target; native HWND/render-target integration is pending.
"""
from __future__ import annotations

import math
from PySide6.QtCore import Qt, QPoint, QPointF, Signal
from PySide6.QtGui import QColor, QPainter, QPen, QBrush, QFont, QPolygonF
from PySide6.QtWidgets import QWidget


class EditorViewport(QWidget):
    objectPicked = Signal(str)
    cameraChanged = Signal()

    def __init__(self, scene, parent=None):
        super().__init__(parent)
        self.scene = scene
        self.selected_id = None
        self.yaw = -35.0
        self.pitch = 24.0
        self.distance = 12.0
        self.pan_x = 0.0
        self.pan_y = 0.0
        self._last = QPoint()
        self._drag_button = None
        self.show_grid = True
        self.show_axes = True
        self.show_bounds = True
        self.setMinimumSize(500, 360)
        self.setFocusPolicy(Qt.FocusPolicy.StrongFocus)
        self.setMouseTracking(True)

    def set_scene(self, scene):
        self.scene = scene
        self.update()

    def set_selection(self, object_id):
        self.selected_id = object_id
        self.update()

    def reset_camera(self):
        self.yaw, self.pitch, self.distance = -35.0, 24.0, 12.0
        self.pan_x = self.pan_y = 0.0
        self.update()

    def set_camera_view(self, view):
        presets = {
            "Perspective": (-35.0, 24.0),
            "Top": (-90.0, 89.0),
            "Front": (-90.0, 0.0),
            "Side": (0.0, 0.0),
        }
        if view in presets:
            self.yaw, self.pitch = presets[view]
            self.update()

    def _project(self, x, y, z):
        yaw = math.radians(self.yaw)
        pitch = math.radians(self.pitch)
        cx = math.cos(yaw) * x - math.sin(yaw) * z
        cz = math.sin(yaw) * x + math.cos(yaw) * z
        cy = math.cos(pitch) * y - math.sin(pitch) * cz
        depth = math.sin(pitch) * y + math.cos(pitch) * cz + self.distance
        scale = min(self.width(), self.height()) * 0.72 / max(2.0, depth)
        return QPointF(self.width() * 0.5 + (cx + self.pan_x) * scale,
                       self.height() * 0.55 - (cy + self.pan_y) * scale), depth

    def _actor_center(self, obj):
        return self._project(*obj.position)[0]

    def paintEvent(self, _event):
        p = QPainter(self)
        p.setRenderHint(QPainter.RenderHint.Antialiasing)
        p.fillRect(self.rect(), QColor("#202832"))
        p.fillRect(0, 0, self.width(), 32, QColor("#171e26"))
        p.setPen(QColor("#b8c7d8"))
        p.setFont(QFont("Segoe UI", 9))
        p.drawText(12, 21, "PERSPECTIVE  |  EDITOR PREVIEW  |  RMB: orbit  •  MMB: pan  •  Wheel: zoom")
        if self.show_grid:
            self._draw_grid(p)
        if self.show_axes:
            self._draw_axes(p)
        ordered = sorted(self.scene.objects, key=lambda o: self._project(*o.position)[1], reverse=True)
        for obj in ordered:
            self._draw_actor(p, obj)
        if not self.scene.objects:
            p.setPen(QColor("#93a3b5"))
            p.drawText(self.rect(), Qt.AlignmentFlag.AlignCenter, "Empty scene")
        p.end()

    def _draw_grid(self, p):
        p.setPen(QPen(QColor("#35414d"), 1))
        for i in range(-10, 11):
            a, _ = self._project(i, 0, -10)
            b, _ = self._project(i, 0, 10)
            c, _ = self._project(-10, 0, i)
            d, _ = self._project(10, 0, i)
            p.drawLine(a, b)
            p.drawLine(c, d)

    def _draw_axes(self, p):
        origin, _ = self._project(0, 0, 0)
        for end, color in [((3, 0, 0), "#e45b5b"), ((0, 3, 0), "#65c47b"), ((0, 0, 3), "#62a9ed")]:
            point, _ = self._project(*end)
            p.setPen(QPen(QColor(color), 2))
            p.drawLine(origin, point)

    def _draw_actor(self, p, obj):
        center, depth = self._project(*obj.position)
        radius = max(5, min(25, 120.0 / max(2, depth)))
        color = QColor(obj.material.get("base_color", "#8aa4c8"))
        if not color.isValid(): color = QColor("#8aa4c8")
        if not obj.visible: color.setAlpha(70)
        p.setPen(QPen(QColor("#f5d76e") if obj.id == self.selected_id else QColor("#101820"),
                      3 if obj.id == self.selected_id else 1))
        p.setBrush(QBrush(color))
        if obj.kind in ("DirectionalLight", "PointLight", "SpotLight"):
            p.drawEllipse(center, radius * 0.65, radius * 0.65)
            p.drawLine(center + QPointF(-radius, -radius), center + QPointF(radius, radius))
            p.drawLine(center + QPointF(-radius, radius), center + QPointF(radius, -radius))
        elif obj.kind == "Camera":
            poly = QPolygonF([center + QPointF(0, -radius), center + QPointF(radius, radius),
                              center + QPointF(-radius, radius)])
            p.drawPolygon(poly)
        else:
            p.drawRoundedRect(center.x()-radius, center.y()-radius, radius*2, radius*2, 3, 3)
        p.setPen(QColor("#e0e7ef"))
        p.setFont(QFont("Segoe UI", 8))
        p.drawText(center + QPointF(radius + 4, 4), obj.name)

    def mousePressEvent(self, event):
        self._last = event.position().toPoint()
        self._drag_button = event.button()
        if event.button() == Qt.MouseButton.LeftButton:
            picked = self._pick(event.position())
            self.objectPicked.emit(picked or "")

    def mouseMoveEvent(self, event):
        current = event.position().toPoint()
        delta = current - self._last
        if self._drag_button == Qt.MouseButton.RightButton:
            self.yaw += delta.x() * 0.45
            self.pitch = max(-80, min(80, self.pitch + delta.y() * 0.35))
            self.update()
        elif self._drag_button == Qt.MouseButton.MiddleButton:
            self.pan_x += delta.x() / max(1, self.width()) * self.distance * 2
            self.pan_y -= delta.y() / max(1, self.height()) * self.distance * 2
            self.update()
        self._last = current

    def mouseReleaseEvent(self, event):
        if event.button() == self._drag_button:
            self._drag_button = None

    def wheelEvent(self, event):
        self.distance = max(2.0, min(80.0, self.distance - event.angleDelta().y() / 120 * 0.8))
        self.update()

    def _pick(self, point):
        best, best_dist = None, 22.0
        for obj in self.scene.objects:
            projected = self._actor_center(obj)
            dist = math.hypot(projected.x() - point.x(), projected.y() - point.y())
            if dist < best_dist:
                best, best_dist = obj.id, dist
        return best

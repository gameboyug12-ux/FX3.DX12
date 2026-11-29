#!/usr/bin/env python3
"""FX3 Table Tennis Editor — PySide6 demo editor and playable table-tennis preview.

The preview is a self-contained editor demo. It is not yet the native DX12
viewport; the FX3 engine currently owns a separate Win32 window.
"""
from __future__ import annotations

import json
import math
import pathlib
import random
import sys
from PySide6.QtCore import Qt, QTimer, QPointF
from PySide6.QtGui import QAction, QColor, QPainter, QPen, QBrush, QFont
from PySide6.QtWidgets import (
    QApplication, QMainWindow, QWidget, QHBoxLayout, QVBoxLayout, QSplitter,
    QTreeWidget, QTreeWidgetItem, QFormLayout, QDoubleSpinBox, QPushButton,
    QLabel, QPlainTextEdit, QFileDialog, QMessageBox, QGroupBox
)


class TableTennisView(QWidget):
    """Interactive top-down table-tennis preview used until the DX12 viewport is embedded."""
    def __init__(self, log):
        super().__init__()
        self.log = log
        self.setMinimumSize(560, 420)
        self.setFocusPolicy(Qt.FocusPolicy.StrongFocus)
        self.running = False
        self.score = [0, 0]
        self.player_x = 0.5
        self.ai_x = 0.5
        self.ball = [0.5, 0.5]
        self.velocity = [0.006, 0.009]
        self.timer = QTimer(self)
        self.timer.timeout.connect(self.step)
        self.setStyleSheet("background:#101923;")
        self.reset_ball()

    def reset_ball(self):
        self.ball = [0.5, 0.5]
        self.velocity = [random.choice([-1, 1]) * 0.004, random.choice([-1, 1]) * 0.008]
        self.update()

    def start(self):
        self.running = True
        self.setFocus()
        self.timer.start(16)
        self.log("Table Tennis: Play started")

    def stop(self):
        self.running = False
        self.timer.stop()
        self.update()
        self.log("Table Tennis: Play stopped")

    def step(self):
        if not self.running:
            return
        x, y = self.ball
        vx, vy = self.velocity
        x += vx
        y += vy
        if x < 0.08 or x > 0.92:
            vx = -vx
            x = max(0.08, min(0.92, x))
        # Simple paddle collision and scoring for the editor preview.
        if vy > 0 and y > 0.84 and abs(x - self.player_x) < 0.15:
            vy = -abs(vy) * 1.04
            self.log("Player hit")
        elif vy < 0 and y < 0.16 and abs(x - self.ai_x) < 0.15:
            vy = abs(vy) * 1.02
        elif y > 1.03:
            self.score[1] += 1
            self.log(f"AI scores — {self.score[0]} : {self.score[1]}")
            self.reset_ball()
            self.velocity[1] = -abs(self.velocity[1])
        elif y < -0.03:
            self.score[0] += 1
            self.log(f"Player scores — {self.score[0]} : {self.score[1]}")
            self.reset_ball()
            self.velocity[1] = abs(self.velocity[1])
        self.ball, self.velocity = [x, y], [vx, vy]
        self.ai_x += max(-0.012, min(0.012, x - self.ai_x))
        self.update()

    def keyPressEvent(self, event):
        if event.key() in (Qt.Key.Key_Left, Qt.Key.Key_A):
            self.player_x = max(0.12, self.player_x - 0.04)
        elif event.key() in (Qt.Key.Key_Right, Qt.Key.Key_D):
            self.player_x = min(0.88, self.player_x + 0.04)
        elif event.key() == Qt.Key.Key_Space and not self.running:
            self.start()
        self.update()

    def mouseMoveEvent(self, event):
        if self.running:
            rect = self.table_rect()
            self.player_x = max(0.12, min(0.88, (event.position().x() - rect.left()) / rect.width()))
            self.update()

    def table_rect(self):
        w, h = self.width(), self.height()
        return (QPointF(w * 0.12, h * 0.08), QPointF(w * 0.88, h * 0.92))

    def paintEvent(self, _event):
        p = QPainter(self)
        p.setRenderHint(QPainter.RenderHint.Antialiasing)
        p.fillRect(self.rect(), QColor("#101923"))
        a, b = self.table_rect()
        from PySide6.QtCore import QRectF
        table = QRectF(a, b)
        p.setPen(QPen(QColor("#e8f1f8"), 3))
        p.setBrush(QBrush(QColor("#147e9a")))
        p.drawRoundedRect(table, 8, 8)
        p.setPen(QPen(QColor("#d8f4f7"), 2))
        p.drawLine(QPointF(table.center().x(), table.top()), QPointF(table.center().x(), table.bottom()))
        net_y = table.center().y()
        p.setPen(QPen(QColor("#f6f7f8"), 5))
        p.drawLine(QPointF(table.left(), net_y), QPointF(table.right(), net_y))
        p.setPen(QPen(QColor("#e8f1f8"), 1))
        p.drawLine(QPointF(table.left(), table.top()), QPointF(table.right(), table.top()))
        p.drawLine(QPointF(table.left(), table.bottom()), QPointF(table.right(), table.bottom()))
        def point(nx, ny):
            return QPointF(table.left() + nx * table.width(), table.top() + ny * table.height())
        for nx, ny, color in [
            (self.ai_x, 0.12, "#f5a623"), (self.player_x, 0.88, "#63d6ff")
        ]:
            q = point(nx, ny)
            p.setPen(Qt.PenStyle.NoPen)
            p.setBrush(QColor(color))
            p.drawRoundedRect(q.x() - 34, q.y() - 9, 68, 18, 8, 8)
        q = point(*self.ball)
        p.setBrush(QColor("#fff2a6"))
        p.setPen(QPen(QColor("#4c3c16"), 1))
        p.drawEllipse(q, 8, 8)
        p.setPen(QColor("#ffffff"))
        p.setFont(QFont("Segoe UI", 15, QFont.Weight.Bold))
        p.drawText(16, 28, f"PLAYER  {self.score[0]}   :   {self.score[1]}  AI")
        p.setFont(QFont("Segoe UI", 9))
        p.drawText(16, self.height() - 12, "Move: A / D or arrow keys • Mouse control while playing")


class FX3TableTennisEditor(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("FX3 Editor 0.4.4 — Table Tennis")
        self.resize(1440, 900)
        self.objects = [
            ("Table", "Mesh"), ("Net", "Mesh"), ("Ball", "Physics Sphere"),
            ("Player Paddle", "Mesh"), ("AI Paddle", "Mesh"), ("Main Camera", "Camera"),
            ("Key Light", "Directional Light")
        ]
        self._build()
        self.log("FX3 Editor ready — Table Tennis sample scene loaded")

    def _build(self):
        bar = self.menuBar()
        file_menu = bar.addMenu("&File")
        for title, fn in [("New Scene", self.new_scene), ("Open Scene…", self.open_scene), ("Save Scene…", self.save_scene)]:
            act = QAction(title, self)
            act.triggered.connect(fn)
            file_menu.addAction(act)
        scene_menu = bar.addMenu("&Scene")
        add = QAction("Add Empty Object", self)
        add.triggered.connect(self.add_object)
        scene_menu.addAction(add)

        central = QWidget()
        layout = QVBoxLayout(central)
        toolbar = QHBoxLayout()
        for text, fn in [("▶ Play", self.play), ("■ Stop", self.stop), ("Reset Score", self.reset_score)]:
            btn = QPushButton(text)
            btn.clicked.connect(fn)
            toolbar.addWidget(btn)
        toolbar.addStretch(1)
        toolbar.addWidget(QLabel("FX3 DX12  |  0.4.4  |  Table Tennis"))
        layout.addLayout(toolbar)

        split = QSplitter(Qt.Orientation.Horizontal)
        left = QWidget()
        lv = QVBoxLayout(left)
        lv.addWidget(QLabel("HIERARCHY"))
        self.tree = QTreeWidget()
        self.tree.setHeaderLabels(["Object", "Component"])
        for name, kind in self.objects:
            self.tree.addTopLevelItem(QTreeWidgetItem([name, kind]))
        lv.addWidget(self.tree)
        split.addWidget(left)

        center = QWidget()
        cv = QVBoxLayout(center)
        cv.addWidget(QLabel("GAME / SCENE PREVIEW"))
        self.view = TableTennisView(self.log)
        cv.addWidget(self.view, 1)
        split.addWidget(center)

        right = QWidget()
        rv = QVBoxLayout(right)
        rv.addWidget(QLabel("INSPECTOR"))
        self.selected_label = QLabel("Table")
        rv.addWidget(self.selected_label)
        group = QGroupBox("Transform")
        form = QFormLayout(group)
        self.spins = []
        for label in ("Position X", "Position Y", "Position Z", "Rotation Y", "Scale"):
            spin = QDoubleSpinBox()
            spin.setRange(-10000, 10000)
            spin.setDecimals(3)
            spin.setValue(1.0 if label == "Scale" else 0.0)
            form.addRow(label, spin)
            self.spins.append(spin)
        rv.addWidget(group)
        scripts = QGroupBox("C# Scripts")
        sv = QVBoxLayout(scripts)
        sv.addWidget(QLabel("BallController.cs"))
        sv.addWidget(QLabel("PlayerController.cs"))
        sv.addWidget(QLabel("AIController.cs"))
        sv.addWidget(QLabel("GameManager.cs"))
        rv.addWidget(scripts)
        rv.addStretch(1)
        split.addWidget(right)
        split.setSizes([250, 850, 300])
        layout.addWidget(split, 1)

        self.console = QPlainTextEdit()
        self.console.setReadOnly(True)
        self.console.setMaximumBlockCount(500)
        self.console.setFixedHeight(120)
        layout.addWidget(QLabel("CONSOLE"))
        layout.addWidget(self.console)
        self.setCentralWidget(central)
        self.tree.currentItemChanged.connect(
            lambda item, _old: self.selected_label.setText(item.text(0) if item else "Nothing selected")
        )

    def log(self, message):
        self.console.appendPlainText(message)

    def play(self):
        self.view.start()

    def stop(self):
        self.view.stop()

    def reset_score(self):
        self.view.score = [0, 0]
        self.view.reset_ball()
        self.log("Score reset to 0 : 0")

    def add_object(self):
        name = f"Empty Object {self.tree.topLevelItemCount() + 1}"
        self.tree.addTopLevelItem(QTreeWidgetItem([name, "Empty"]))
        self.log(f"Added {name}")

    def new_scene(self):
        if QMessageBox.question(self, "New scene", "Load a fresh Table Tennis scene?") == QMessageBox.StandardButton.Yes:
            self.tree.clear()
            for name, kind in self.objects:
                self.tree.addTopLevelItem(QTreeWidgetItem([name, kind]))
            self.reset_score()
            self.log("New Table Tennis scene created")

    def open_scene(self):
        path, _ = QFileDialog.getOpenFileName(self, "Open FX3 scene", "", "FX3 scene (*.fx3scene *.json)")
        if not path:
            return
        try:
            data = json.loads(pathlib.Path(path).read_text(encoding="utf-8"))
            self.tree.clear()
            for obj in data.get("objects", []):
                self.tree.addTopLevelItem(QTreeWidgetItem([str(obj.get("name", "Object")), str(obj.get("type", "Empty"))]))
            self.log(f"Loaded scene document: {path}")
        except Exception as exc:
            QMessageBox.critical(self, "Open failed", str(exc))

    def save_scene(self):
        path, _ = QFileDialog.getSaveFileName(self, "Save FX3 scene", "TableTennis.fx3scene", "FX3 scene (*.fx3scene)")
        if not path:
            return
        payload = {"format": "FX3Scene", "version": 1, "objects": [
            {"id": str(i), "name": self.tree.topLevelItem(i).text(0),
             "type": self.tree.topLevelItem(i).text(1),
             "position": [0, 0, 0], "rotation": [0, 0, 0], "scale": [1, 1, 1],
             "mesh": "", "material": {"base_color": "#147e9a", "metallic": 0, "roughness": 0.5, "texture": ""}}
            for i in range(self.tree.topLevelItemCount())
        ]}
        pathlib.Path(path).write_text(json.dumps(payload, indent=2), encoding="utf-8")
        self.log(f"Saved scene: {path}")

    def closeEvent(self, event):
        self.view.stop()
        event.accept()


def main():
    app = QApplication(sys.argv)
    app.setStyle("Fusion")
    window = FX3TableTennisEditor()
    window.show()
    return app.exec()


if __name__ == "__main__":
    raise SystemExit(main())

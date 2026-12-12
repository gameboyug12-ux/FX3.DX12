"""Additional UE-style workspace widgets for the FX3 editor.

These widgets are deliberately editor-side tools. They edit scene/project metadata and
never pretend to provide engine systems that are not connected yet.
"""
from __future__ import annotations

import json
import pathlib
from PySide6.QtCore import Qt, Signal
from PySide6.QtGui import QAction
from PySide6.QtWidgets import (
    QWidget, QVBoxLayout, QHBoxLayout, QGridLayout, QLabel, QPushButton,
    QToolButton, QLineEdit, QComboBox, QTreeWidget, QTreeWidgetItem,
    QPlainTextEdit, QFormLayout, QDoubleSpinBox, QCheckBox, QGroupBox,
    QTabWidget, QListWidget, QListWidgetItem, QSplitter, QFileDialog,
    QMessageBox, QMenu, QSpinBox, QFrame
)


class PanelHeader(QWidget):
    """Compact title/search strip shared by workspace panels."""
    def __init__(self, title: str, parent=None):
        super().__init__(parent)
        row = QHBoxLayout(self)
        row.setContentsMargins(4, 3, 4, 3)
        label = QLabel(title.upper())
        label.setStyleSheet("font-weight:700; letter-spacing:1px; color:#c5d0dc;")
        row.addWidget(label)
        row.addStretch(1)
        self.search = QLineEdit()
        self.search.setMaximumWidth(190)
        self.search.setPlaceholderText("Filter…")
        row.addWidget(self.search)


class PlaceActorsPanel(QWidget):
    """Searchable actor palette. Double-click adds the selected actor."""
    actorRequested = Signal(str)

    CATEGORIES = {
        "Basic": [("Empty Actor", "Empty"), ("Static Mesh", "StaticMesh")],
        "Lights": [("Directional Light", "DirectionalLight"),
                   ("Point Light", "PointLight"), ("Spot Light", "SpotLight")],
        "Cinematic": [("Camera Actor", "Camera")],
    }

    def __init__(self, parent=None):
        super().__init__(parent)
        root = QVBoxLayout(self)
        root.setContentsMargins(4, 4, 4, 4)
        self.header = PanelHeader("Place Actors")
        root.addWidget(self.header)
        self.tabs = QTabWidget()
        self.lists = {}
        for category, entries in self.CATEGORIES.items():
            listing = QListWidget()
            for label, kind in entries:
                item = QListWidgetItem(label)
                item.setData(Qt.ItemDataRole.UserRole, kind)
                listing.addItem(item)
            listing.itemDoubleClicked.connect(self._activate)
            self.lists[category] = listing
            self.tabs.addTab(listing, category)
        root.addWidget(self.tabs, 1)
        self.header.search.textChanged.connect(self._filter)

    def _activate(self, item):
        self.actorRequested.emit(item.data(Qt.ItemDataRole.UserRole))

    def _filter(self, value):
        needle = value.casefold()
        for listing in self.lists.values():
            for i in range(listing.count()):
                item = listing.item(i)
                item.setHidden(bool(needle) and needle not in item.text().casefold())


class WorldSettingsPanel(QWidget):
    """Editable world-level metadata, emitted to the owning editor."""
    settingsChanged = Signal(dict)

    def __init__(self, parent=None):
        super().__init__(parent)
        self._loading = False
        root = QVBoxLayout(self)
        root.setContentsMargins(6, 6, 6, 6)
        root.addWidget(PanelHeader("World Settings"))
        general = QGroupBox("World")
        form = QFormLayout(general)
        self.world_name = QLineEdit("Main World")
        self.world_type = QComboBox()
        self.world_type.addItems(["Default", "Empty", "Streaming", "Simulation"])
        self.persistent = QCheckBox("Persistent world")
        self.persistent.setChecked(True)
        form.addRow("Name", self.world_name)
        form.addRow("World Type", self.world_type)
        form.addRow(self.persistent)
        root.addWidget(general)
        physics = QGroupBox("Physics")
        pf = QFormLayout(physics)
        self.gravity = []
        for axis, value in zip("XYZ", (0.0, -9.81, 0.0)):
            spin = QDoubleSpinBox()
            spin.setRange(-1000, 1000)
            spin.setDecimals(3)
            spin.setValue(value)
            spin.setPrefix(axis + " ")
            self.gravity.append(spin)
            pf.addRow("Gravity " + axis, spin)
        self.fixed_step = QDoubleSpinBox()
        self.fixed_step.setRange(1, 240)
        self.fixed_step.setValue(60)
        self.fixed_step.setSuffix(" Hz")
        pf.addRow("Fixed Update", self.fixed_step)
        root.addWidget(physics)
        rendering = QGroupBox("Rendering")
        rf = QFormLayout(rendering)
        self.renderer = QComboBox()
        self.renderer.addItems(["DirectX 12", "Vulkan", "Null"])
        self.vsync = QCheckBox("Vertical Sync")
        self.vsync.setChecked(True)
        self.exposure = QDoubleSpinBox()
        self.exposure.setRange(-10, 10)
        self.exposure.setValue(0)
        rf.addRow("RHI", self.renderer)
        rf.addRow(self.vsync)
        rf.addRow("Exposure", self.exposure)
        root.addWidget(rendering)
        apply = QPushButton("Apply World Settings")
        apply.clicked.connect(self.apply)
        root.addWidget(apply)
        root.addStretch(1)

    def apply(self):
        self.settingsChanged.emit({
            "world_name": self.world_name.text().strip() or "Main World",
            "world_type": self.world_type.currentText(),
            "persistent": self.persistent.isChecked(),
            "gravity": [axis.value() for axis in self.gravity],
            "fixed_hz": self.fixed_step.value(),
            "renderer": self.renderer.currentText(),
            "vsync": self.vsync.isChecked(),
            "exposure": self.exposure.value(),
        })


class LayersPanel(QWidget):
    """Simple visibility/layer organizer for scene actors."""
    visibilityRequested = Signal(str, bool)
    selectionRequested = Signal(str)

    def __init__(self, parent=None):
        super().__init__(parent)
        root = QVBoxLayout(self)
        root.setContentsMargins(4, 4, 4, 4)
        self.header = PanelHeader("Layers")
        root.addWidget(self.header)
        self.tree = QTreeWidget()
        self.tree.setHeaderLabels(["Layer / Actor", "Visible"])
        root.addWidget(self.tree, 1)
        self.header.search.textChanged.connect(self.filter)
        self.tree.itemDoubleClicked.connect(self._select)
        self.tree.itemChanged.connect(self._visibility)
        self._objects = {}

    def set_scene(self, scene):
        # Building the tree changes check states. Do not let those setup changes
        # trigger visibilityRequested -> editor.refresh_all -> set_scene recursion.
        self.tree.blockSignals(True)
        try:
            self.tree.clear()
            self._objects.clear()
            groups = {}
            for obj in scene.objects:
                group_name = getattr(obj, "layer", "") or "Default"
                if group_name not in groups:
                    group = QTreeWidgetItem([group_name, ""])
                    self.tree.addTopLevelItem(group)
                    groups[group_name] = group
                item = QTreeWidgetItem([obj.name, ""])
                item.setData(0, Qt.ItemDataRole.UserRole, obj.id)
                item.setCheckState(
                    1, Qt.CheckState.Checked if obj.visible else Qt.CheckState.Unchecked
                )
                groups[group_name].addChild(item)
                self._objects[obj.id] = item
            self.tree.expandAll()
        finally:
            self.tree.blockSignals(False)

    def _visibility(self, item, column):
        if column != 1:
            return
        object_id = item.data(0, Qt.ItemDataRole.UserRole)
        if object_id:
            self.visibilityRequested.emit(
                object_id, item.checkState(1) == Qt.CheckState.Checked)

    def _select(self, item, column):
        object_id = item.data(0, Qt.ItemDataRole.UserRole)
        if object_id:
            self.selectionRequested.emit(object_id)

    def filter(self, value):
        needle = value.casefold()
        for object_id, item in self._objects.items():
            item.setHidden(bool(needle) and needle not in item.text(0).casefold())


class AssetDetailsPanel(QWidget):
    """Read-only metadata inspector for a selected file in Content Browser."""
    def __init__(self, parent=None):
        super().__init__(parent)
        root = QVBoxLayout(self)
        root.setContentsMargins(6, 6, 6, 6)
        root.addWidget(PanelHeader("Asset Details"))
        self.name = QLabel("No asset selected")
        self.name.setWordWrap(True)
        self.name.setStyleSheet("font-weight:700;")
        root.addWidget(self.name)
        self.details = QPlainTextEdit()
        self.details.setReadOnly(True)
        self.details.setMaximumBlockCount(200)
        root.addWidget(self.details, 1)

    def inspect(self, filename: str):
        path = pathlib.Path(filename)
        if not path.exists() or not path.is_file():
            self.name.setText("No asset selected")
            self.details.clear()
            return
        stat = path.stat()
        self.name.setText(path.name)
        self.details.setPlainText(
            f"Path: {path}\nType: {path.suffix.lower() or 'file'}\n"
            f"Size: {stat.st_size:,} bytes\nModified: {stat.st_mtime:.0f}"
        )


class StatisticsPanel(QWidget):
    """Live editor statistics; these are scene/editor counters, not GPU timings."""
    def __init__(self, parent=None):
        super().__init__(parent)
        root = QVBoxLayout(self)
        root.setContentsMargins(6, 6, 6, 6)
        root.addWidget(PanelHeader("Statistics"))
        self.labels = {}
        for key, title in (("actors", "Actors"), ("visible", "Visible Actors"),
                           ("components", "Components"), ("selected", "Selected"),
                           ("assets", "Scanned Assets")):
            row = QHBoxLayout()
            row.addWidget(QLabel(title))
            row.addStretch(1)
            value = QLabel("0")
            value.setStyleSheet("font-weight:700;")
            row.addWidget(value)
            root.addLayout(row)
            self.labels[key] = value
        root.addStretch(1)

    def update_scene(self, scene, selected_id=None, asset_count=0):
        objects = list(scene.objects)
        self.labels["actors"].setText(str(len(objects)))
        self.labels["visible"].setText(str(sum(1 for obj in objects if obj.visible)))
        self.labels["components"].setText(str(sum(len(obj.components) for obj in objects)))
        selected = scene.find(selected_id) if selected_id else None
        self.labels["selected"].setText(selected.name if selected else "None")
        self.labels["assets"].setText(str(asset_count))


class SceneTabsPanel(QWidget):
    """Small scene-document tab strip. First version tracks the active scene only."""
    sceneRequested = Signal(str)

    def __init__(self, parent=None):
        super().__init__(parent)
        row = QHBoxLayout(self)
        row.setContentsMargins(6, 2, 6, 2)
        self.tabs = QTabWidget()
        self.tabs.setTabsClosable(False)
        self.tabs.addTab(QLabel("Current scene"), "Main")
        row.addWidget(self.tabs, 1)
        self.path_label = QLabel("Unsaved")
        self.path_label.setStyleSheet("color:#91a0af;")
        row.addWidget(self.path_label)

    def set_scene_path(self, path):
        self.path_label.setText(str(path) if path else "Unsaved")


class WorkspaceCommandPanel(QWidget):
    """A small command palette for common editor actions."""
    commandRequested = Signal(str)

    COMMANDS = [
        ("Save Scene", "save"), ("Add Actor", "add_actor"),
        ("Validate Scene", "validate"), ("Reset Viewport", "reset_view"),
        ("Refresh Assets", "refresh_assets"), ("Open Project", "open_project"),
        ("World Settings", "world_settings"), ("Project Settings", "project_settings"),
    ]

    def __init__(self, parent=None):
        super().__init__(parent)
        root = QVBoxLayout(self)
        root.setContentsMargins(4, 4, 4, 4)
        self.search = QLineEdit()
        self.search.setPlaceholderText("Search commands…")
        root.addWidget(self.search)
        self.list = QListWidget()
        for label, command in self.COMMANDS:
            item = QListWidgetItem(label)
            item.setData(Qt.ItemDataRole.UserRole, command)
            self.list.addItem(item)
        root.addWidget(self.list, 1)
        self.search.textChanged.connect(self._filter)
        self.list.itemDoubleClicked.connect(
            lambda item: self.commandRequested.emit(item.data(Qt.ItemDataRole.UserRole)))

    def _filter(self, value):
        needle = value.casefold()
        for i in range(self.list.count()):
            item = self.list.item(i)
            item.setHidden(bool(needle) and needle not in item.text().casefold())


class ViewportToolbar(QWidget):
    """Viewport-local controls; toggles are stateful and do not claim renderer features."""
    optionChanged = Signal(str, bool)

    def __init__(self, parent=None):
        super().__init__(parent)
        row = QHBoxLayout(self)
        row.setContentsMargins(4, 2, 4, 2)
        self.buttons = {}
        for label, key, default in (
            ("Grid", "grid", True), ("World Axes", "axes", True),
            ("Stats", "stats", False),
        ):
            button = QToolButton()
            button.setText(label)
            button.setCheckable(True)
            button.setChecked(default)
            button.toggled.connect(lambda checked, name=key: self.optionChanged.emit(name, checked))
            row.addWidget(button)
            self.buttons[key] = button
        row.addStretch(1)
        self.camera = QComboBox()
        self.camera.addItems(["Perspective", "Top", "Front", "Side"])
        row.addWidget(self.camera)

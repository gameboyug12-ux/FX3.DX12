"""Dockable editor panels: outliner, inspector, console and asset browser."""
from __future__ import annotations

import pathlib
from PySide6.QtCore import Qt, Signal
from PySide6.QtGui import QAction
from PySide6.QtWidgets import (
    QWidget, QVBoxLayout, QHBoxLayout, QTreeWidget, QTreeWidgetItem, QLineEdit,
    QLabel, QFormLayout, QDoubleSpinBox, QCheckBox, QComboBox, QPushButton,
    QPlainTextEdit, QFileSystemModel, QTreeView, QSplitter, QColorDialog,
    QGroupBox, QToolButton, QMenu, QFileDialog
)
from .model import OBJECT_TYPES, COMPONENT_TYPES, scan_assets


class OutlinerPanel(QWidget):
    selectionChanged = Signal(str)
    renameRequested = Signal(str, str)
    visibilityChanged = Signal(str, bool)

    def __init__(self, parent=None):
        super().__init__(parent)
        layout = QVBoxLayout(self)
        tools = QHBoxLayout()
        self.filter = QLineEdit()
        self.filter.setPlaceholderText("Search actors…")
        self.filter.textChanged.connect(self._filter)
        tools.addWidget(self.filter)
        layout.addLayout(tools)
        self.tree = QTreeWidget()
        self.tree.setHeaderLabels(["World Outliner", "Type"])
        self.tree.setAlternatingRowColors(True)
        self.tree.currentItemChanged.connect(self._selected)
        self.tree.setContextMenuPolicy(Qt.ContextMenuPolicy.CustomContextMenu)
        self.tree.customContextMenuRequested.connect(self._context)
        layout.addWidget(self.tree)
        self.scene = None
        self._items = {}

    def set_scene(self, scene):
        self.scene = scene
        self.refresh()

    def refresh(self, selected_id=None):
        # Rebuilding the tree and restoring the current item must not emit
        # currentItemChanged: the main window handles that signal by updating
        # the Outliner again, which otherwise causes recursive refresh calls.
        was_blocked = self.tree.blockSignals(True)
        try:
            self.tree.clear()
            self._items.clear()
            root = QTreeWidgetItem(["World", "Level"])
            self.tree.addTopLevelItem(root)
            for obj in self.scene.objects if self.scene else []:
                item = QTreeWidgetItem([obj.name, obj.kind])
                item.setData(0, Qt.ItemDataRole.UserRole, obj.id)
                item.setCheckState(0, Qt.CheckState.Checked if obj.visible else Qt.CheckState.Unchecked)
                if obj.locked:
                    item.setText(1, obj.kind + " 🔒")
                self._items[obj.id] = item
                (self._items.get(obj.parent_id, root)).addChild(item)
                if obj.id == selected_id:
                    self.tree.setCurrentItem(item)
            root.setExpanded(True)
            self._filter(self.filter.text())
        finally:
            self.tree.blockSignals(was_blocked)

    def _selected(self, item, _old):
        if item:
            object_id = item.data(0, Qt.ItemDataRole.UserRole)
            if object_id:
                self.selectionChanged.emit(object_id)

    def _filter(self, text):
        needle = text.casefold()
        for object_id, item in self._items.items():
            item.setHidden(bool(needle) and not (needle in item.text(0).casefold() or
                                                  needle in item.text(1).casefold()))

    def _context(self, point):
        item = self.tree.itemAt(point)
        if not item: return
        object_id = item.data(0, Qt.ItemDataRole.UserRole)
        if not object_id: return
        menu = QMenu(self)
        rename = menu.addAction("Rename")
        duplicate = menu.addAction("Duplicate")
        delete = menu.addAction("Delete")
        chosen = menu.exec(self.tree.viewport().mapToGlobal(point))
        if chosen == rename:
            self.tree.editItem(item, 0)
        elif chosen == duplicate:
            item.setData(0, Qt.ItemDataRole.UserRole + 1, "duplicate")
            self.renameRequested.emit(object_id, "__duplicate__")
        elif chosen == delete:
            self.renameRequested.emit(object_id, "__delete__")


class InspectorPanel(QWidget):
    propertyEdited = Signal(str, str, object)
    renameEdited = Signal(str, str)

    def __init__(self, parent=None):
        super().__init__(parent)
        self.object_id = None
        self._loading = False
        root = QVBoxLayout(self)
        self.header = QLabel("No object selected")
        self.header.setStyleSheet("font-weight:600;padding:5px;")
        root.addWidget(self.header)
        self.name = QLineEdit()
        self.name.editingFinished.connect(self._rename)
        self.kind = QComboBox()
        self.kind.addItems(OBJECT_TYPES)
        self.kind.currentTextChanged.connect(lambda value: self._emit("kind", value))
        identity = QGroupBox("Actor")
        form = QFormLayout(identity)
        form.addRow("Name", self.name)
        form.addRow("Type", self.kind)
        root.addWidget(identity)
        mesh_group = QGroupBox("Mesh Asset")
        mesh_row = QHBoxLayout(mesh_group)
        self.mesh = QLineEdit()
        self.mesh.setPlaceholderText("Assign .obj / .fbx / .gltf / .glb")
        self.mesh.editingFinished.connect(lambda: self._emit("mesh", self.mesh.text()))
        browse_mesh = QPushButton("Browse…")
        browse_mesh.clicked.connect(self._browse_mesh)
        mesh_row.addWidget(self.mesh, 1)
        mesh_row.addWidget(browse_mesh)
        root.addWidget(mesh_group)
        transform = QGroupBox("Transform")
        tf = QFormLayout(transform)
        self.vectors = {}
        for label, key, defaults in [
            ("Location", "position", (0, 0, 0)), ("Rotation", "rotation", (0, 0, 0)),
            ("Scale", "scale", (1, 1, 1))
        ]:
            row = QWidget()
            row_layout = QHBoxLayout(row)
            row_layout.setContentsMargins(0, 0, 0, 0)
            self.vectors[key] = []
            for axis, default in zip("XYZ", defaults):
                spin = QDoubleSpinBox()
                spin.setRange(-100000, 100000)
                spin.setDecimals(3)
                spin.setSingleStep(0.1)
                spin.setValue(default)
                spin.setPrefix(axis + " ")
                spin.valueChanged.connect(lambda _v, k=key: self._vector(k))
                row_layout.addWidget(spin)
                self.vectors[key].append(spin)
            tf.addRow(label, row)
        root.addWidget(transform)
        material = QGroupBox("Material")
        mf = QFormLayout(material)
        self.color = QPushButton("Choose Base Color")
        self.color.clicked.connect(self._choose_color)
        self.metallic = QDoubleSpinBox()
        self.roughness = QDoubleSpinBox()
        for spin in (self.metallic, self.roughness):
            spin.setRange(0, 1)
            spin.setSingleStep(0.05)
            spin.setDecimals(3)
        self.metallic.valueChanged.connect(lambda v: self._emit("material.metallic", v))
        self.roughness.valueChanged.connect(lambda v: self._emit("material.roughness", v))
        mf.addRow("Base Color", self.color)
        mf.addRow("Metallic", self.metallic)
        mf.addRow("Roughness", self.roughness)
        root.addWidget(material)
        components = QGroupBox("Components")
        cv = QVBoxLayout(components)
        self.component_list = QTreeWidget()
        self.component_list.setHeaderLabels(["Component", "Enabled"])
        cv.addWidget(self.component_list)
        self.add_component = QComboBox()
        self.add_component.addItems(COMPONENT_TYPES)
        add = QPushButton("Add Component")
        add.clicked.connect(lambda: self._emit("add_component", self.add_component.currentText()))
        cv.addWidget(add)
        root.addWidget(components)
        root.addStretch(1)
        self.setEnabled(False)

    def bind(self, obj):
        self._loading = True
        self.object_id = obj.id if obj else None
        self.setEnabled(obj is not None)
        if not obj:
            self.header.setText("No object selected")
            self._loading = False
            return
        self.header.setText(obj.kind)
        self.name.setText(obj.name)
        self.kind.setCurrentText(obj.kind if obj.kind in OBJECT_TYPES else "Empty")
        self.mesh.setText(str(getattr(obj, "mesh", "")))
        for key in self.vectors:
            for spin, value in zip(self.vectors[key], getattr(obj, key)):
                spin.setValue(value)
        mat = obj.material
        self.color.setText(str(mat.get("base_color", "#8aa4c8")))
        self.metallic.setValue(float(mat.get("metallic", 0)))
        self.roughness.setValue(float(mat.get("roughness", 0.55)))
        self.component_list.clear()
        for component in obj.components:
            self.component_list.addTopLevelItem(QTreeWidgetItem([component.kind, "Yes" if component.enabled else "No"]))
        self._loading = False

    def _emit(self, key, value):
        if not self._loading and self.object_id:
            self.propertyEdited.emit(self.object_id, key, value)

    def _vector(self, key):
        self._emit(key, [s.value() for s in self.vectors[key]])

    def _rename(self):
        if self.object_id and not self._loading:
            self.renameEdited.emit(self.object_id, self.name.text())

    def _choose_color(self):
        color = QColorDialog.getColor(parent=self, title="Actor base color")
        if color.isValid():
            self.color.setText(color.name())
            self._emit("material.base_color", color.name())

    def _browse_mesh(self):
        path, _ = QFileDialog.getOpenFileName(
            self, "Assign Mesh Asset", "",
            "3D Meshes (*.obj *.fbx *.gltf *.glb *.dae *.stl);;All Files (*)")
        if path:
            self.mesh.setText(path)
            self._emit("mesh", path)


class ConsolePanel(QPlainTextEdit):
    def __init__(self, parent=None):
        super().__init__(parent)
        self.setReadOnly(True)
        self.setMaximumBlockCount(3000)
        self.setPlaceholderText("FX3 output log…")
        self.setStyleSheet("background:#111820;color:#c7d3df;font-family:Consolas,monospace;")

    def write(self, message, level="INFO"):
        self.appendPlainText(f"[{level}] {message}")


class ContentBrowserPanel(QWidget):
    assetActivated = Signal(str)

    def __init__(self, parent=None):
        super().__init__(parent)
        layout = QVBoxLayout(self)
        row = QHBoxLayout()
        self.path = QLineEdit()
        self.path.setPlaceholderText("Project Content folder")
        browse = QPushButton("Browse…")
        browse.clicked.connect(self._browse)
        refresh = QPushButton("Refresh")
        refresh.clicked.connect(self.refresh)
        row.addWidget(self.path, 1)
        row.addWidget(browse)
        row.addWidget(refresh)
        layout.addLayout(row)
        self.model = QFileSystemModel(self)
        self.model.setRootPath("")
        self.tree = QTreeView()
        self.tree.setModel(self.model)
        self.tree.setColumnWidth(0, 260)
        for column in (1, 2, 3): self.tree.hideColumn(column)
        self.tree.doubleClicked.connect(self._activate)
        layout.addWidget(self.tree, 1)
        self.set_root(pathlib.Path.cwd())

    def set_root(self, path):
        root = pathlib.Path(path)
        self.path.setText(str(root))
        self.model.setRootPath(str(root))
        self.tree.setRootIndex(self.model.index(str(root)))

    def _browse(self):
        from PySide6.QtWidgets import QFileDialog
        path = QFileDialog.getExistingDirectory(self, "Select Content folder", self.path.text())
        if path: self.set_root(path)

    def refresh(self):
        self.model.setRootPath(self.path.text())
        self.tree.setRootIndex(self.model.index(self.path.text()))

    def _activate(self, index):
        self.assetActivated.emit(self.model.filePath(index))

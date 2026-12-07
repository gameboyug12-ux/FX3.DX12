"""Project material asset browser/editor for FX3 .fx3mat files."""
from __future__ import annotations

import json
import pathlib

from PySide6.QtCore import Qt, Signal
from PySide6.QtGui import QColor
from PySide6.QtWidgets import (
    QDialog, QVBoxLayout, QHBoxLayout, QFormLayout, QListWidget, QListWidgetItem,
    QLabel, QLineEdit, QPushButton, QDoubleSpinBox, QColorDialog, QFileDialog,
    QMessageBox, QSplitter, QWidget
)


DEFAULT_MATERIAL = {
    "name": "New Material",
    "base_color": "#8aa4c8",
    "emissive": "#000000",
    "metallic": 0.0,
    "roughness": 0.55,
    "texture": "",
}


class MaterialLibraryDialog(QDialog):
    """Create, browse, edit, serialize and apply project material assets."""
    materialApplied = Signal(dict)

    def __init__(self, project_root, current_material=None, parent=None):
        super().__init__(parent)
        self.setWindowTitle("FX3 Material & Texture Library")
        self.resize(900, 600)
        self.project_root = pathlib.Path(project_root)
        self.material_dir = self.project_root / "Materials"
        self.material_dir.mkdir(parents=True, exist_ok=True)
        self.current_path = None
        self._loading = False
        self.material = dict(DEFAULT_MATERIAL)
        if current_material:
            self.material.update(current_material)

        root = QVBoxLayout(self)
        split = QSplitter(Qt.Orientation.Horizontal)
        left = QWidget()
        left_layout = QVBoxLayout(left)
        left_layout.addWidget(QLabel("PROJECT MATERIALS  (*.fx3mat)"))
        self.listing = QListWidget()
        self.listing.itemDoubleClicked.connect(self._list_open)
        left_layout.addWidget(self.listing, 1)
        buttons = QHBoxLayout()
        new_btn = QPushButton("New")
        new_btn.clicked.connect(self.new_material)
        open_btn = QPushButton("Open…")
        open_btn.clicked.connect(self.open_material)
        buttons.addWidget(new_btn)
        buttons.addWidget(open_btn)
        left_layout.addLayout(buttons)
        split.addWidget(left)

        right = QWidget()
        right_layout = QVBoxLayout(right)
        form = QFormLayout()
        self.name = QLineEdit()
        form.addRow("Asset Name", self.name)
        self.base_color = QPushButton()
        self.base_color.clicked.connect(lambda: self._pick_color("base_color", self.base_color))
        form.addRow("Base Color / Albedo", self.base_color)
        self.emissive = QPushButton()
        self.emissive.clicked.connect(lambda: self._pick_color("emissive", self.emissive))
        form.addRow("Emissive", self.emissive)
        self.metallic = self._spin()
        self.roughness = self._spin()
        form.addRow("Metallic", self.metallic)
        form.addRow("Roughness", self.roughness)
        texture_row = QHBoxLayout()
        self.texture = QLineEdit()
        self.texture.setPlaceholderText("Optional texture file path")
        browse_texture = QPushButton("Browse…")
        browse_texture.clicked.connect(self._browse_texture)
        texture_row.addWidget(self.texture, 1)
        texture_row.addWidget(browse_texture)
        form.addRow("Base Color Texture", texture_row)
        right_layout.addLayout(form)
        self.preview = QLabel("Material Preview")
        self.preview.setMinimumHeight(140)
        self.preview.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self.preview.setStyleSheet("border:1px solid #56616d; font-weight:700;")
        right_layout.addWidget(self.preview)
        right_layout.addStretch(1)
        actions = QHBoxLayout()
        save = QPushButton("Save")
        save.clicked.connect(self.save_material)
        save_as = QPushButton("Save As…")
        save_as.clicked.connect(lambda: self.save_material(save_as=True))
        apply = QPushButton("Apply to Selected Actor")
        apply.clicked.connect(self.apply_material)
        actions.addWidget(save)
        actions.addWidget(save_as)
        actions.addStretch(1)
        actions.addWidget(apply)
        right_layout.addLayout(actions)
        split.addWidget(right)
        split.setSizes([280, 620])
        root.addWidget(split, 1)
        self.metallic.valueChanged.connect(self._refresh_preview)
        self.roughness.valueChanged.connect(self._refresh_preview)
        self.name.textChanged.connect(self._refresh_preview)
        self.texture.textChanged.connect(self._refresh_preview)
        self.reload_list()
        self._bind(self.material)

    def _spin(self):
        spin = QDoubleSpinBox()
        spin.setRange(0.0, 1.0)
        spin.setDecimals(3)
        spin.setSingleStep(0.05)
        return spin

    def reload_list(self):
        self.listing.clear()
        for path in sorted(self.material_dir.glob("*.fx3mat")):
            item = QListWidgetItem(path.stem)
            item.setData(Qt.ItemDataRole.UserRole, str(path))
            self.listing.addItem(item)

    def _bind(self, material):
        self._loading = True
        self.material = dict(DEFAULT_MATERIAL)
        self.material.update(material or {})
        self.name.setText(str(self.material.get("name", "Material")))
        self._set_color_button(self.base_color, self.material.get("base_color", "#8aa4c8"))
        self._set_color_button(self.emissive, self.material.get("emissive", "#000000"))
        self.metallic.setValue(float(self.material.get("metallic", 0.0)))
        self.roughness.setValue(float(self.material.get("roughness", 0.55)))
        self.texture.setText(str(self.material.get("texture", "")))
        self._loading = False
        self._refresh_preview()

    def _set_color_button(self, button, value):
        button.setText(str(value))
        button.setStyleSheet(f"background:{value}; color:#ffffff; padding:7px;")

    def _pick_color(self, key, button):
        initial = self.material.get(key, "#ffffff")
        color = QColorDialog.getColor(QColor(initial), self, "Choose " + key)
        if color.isValid():
            self.material[key] = color.name()
            self._set_color_button(button, color.name())
            self._refresh_preview()

    def _browse_texture(self):
        path, _ = QFileDialog.getOpenFileName(
            self, "Select Texture", str(self.project_root),
            "Textures (*.png *.jpg *.jpeg *.bmp *.tga *.dds *.tif *.tiff);;All Files (*)")
        if path:
            self.texture.setText(path)

    def _refresh_preview(self, *_):
        color = self.base_color.text() or "#8aa4c8"
        texture_name = pathlib.Path(self.texture.text()).name if self.texture.text() else "No texture assigned"
        self.preview.setText(
            f"{self.name.text()}\nAlbedo {color}   •   Metallic {self.metallic.value():.2f}"
            f"   •   Roughness {self.roughness.value():.2f}\n{texture_name}"
        )
        self.preview.setStyleSheet(f"background:{color}; color:#fff; border:1px solid #56616d; font-weight:700;")

    def _collect(self):
        return {
            "name": self.name.text().strip() or "Material",
            "base_color": self.base_color.text() or "#8aa4c8",
            "emissive": self.emissive.text() or "#000000",
            "metallic": self.metallic.value(),
            "roughness": self.roughness.value(),
            "texture": self.texture.text().strip(),
        }

    def new_material(self):
        self.current_path = None
        self._bind(DEFAULT_MATERIAL)
        self.name.setText("New Material")
        self.listing.clearSelection()

    def _list_open(self, item):
        path = pathlib.Path(item.data(Qt.ItemDataRole.UserRole))
        self._load_path(path)

    def open_material(self):
        path, _ = QFileDialog.getOpenFileName(
            self, "Open FX3 Material", str(self.material_dir), "FX3 Material (*.fx3mat);;JSON (*.json)")
        if path:
            self._load_path(path)

    def _load_path(self, path):
        try:
            payload = json.loads(pathlib.Path(path).read_text(encoding="utf-8"))
            material = payload.get("material", payload)
            if not isinstance(material, dict):
                raise ValueError("Material payload must be a JSON object")
            self.current_path = pathlib.Path(path)
            self._bind(material)
        except Exception as exc:
            QMessageBox.critical(self, "Load Material Failed", str(exc))

    def save_material(self, save_as=False):
        path = self.current_path
        if save_as or path is None:
            suggested = self.material_dir / (self.name.text().strip().replace(" ", "_") + ".fx3mat")
            chosen, _ = QFileDialog.getSaveFileName(
                self, "Save FX3 Material", str(suggested), "FX3 Material (*.fx3mat)")
            if not chosen:
                return
            path = pathlib.Path(chosen)
            if path.suffix.lower() != ".fx3mat":
                path = path.with_suffix(".fx3mat")
        try:
            path.parent.mkdir(parents=True, exist_ok=True)
            payload = {"format": "FX3Material", "version": 1, "material": self._collect()}
            path.write_text(json.dumps(payload, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
            self.current_path = path
            self.material = payload["material"]
            self.reload_list()
            matches = self.listing.findItems(path.stem, Qt.MatchFlag.MatchExactly)
            if matches:
                self.listing.setCurrentItem(matches[0])
            QMessageBox.information(self, "Material Saved", f"Saved material asset:\n{path}")
        except OSError as exc:
            QMessageBox.critical(self, "Save Material Failed", str(exc))

    def apply_material(self):
        self.materialApplied.emit(self._collect())
        self.accept()

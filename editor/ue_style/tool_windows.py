"""Auxiliary editor tools: material lab, C# workbench, physics and project settings."""
from __future__ import annotations

import json
import pathlib
from PySide6.QtCore import Qt, Signal
from PySide6.QtGui import QColor, QFont, QAction
from PySide6.QtWidgets import (
    QDialog, QWidget, QVBoxLayout, QHBoxLayout, QFormLayout, QLineEdit,
    QPushButton, QLabel, QPlainTextEdit, QDoubleSpinBox, QCheckBox, QComboBox,
    QColorDialog, QTabWidget, QTableWidget, QTableWidgetItem, QFileDialog,
    QMessageBox, QGroupBox, QSpinBox, QSplitter
)


class MaterialLab(QDialog):
    materialChanged = Signal(dict)

    def __init__(self, material=None, parent=None):
        super().__init__(parent)
        self.setWindowTitle("FX3 Material Lab")
        self.resize(520, 560)
        self.material = dict(material or {})
        self.material.setdefault("name", "New Material")
        self.material.setdefault("base_color", "#8aa4c8")
        self.material.setdefault("metallic", 0.0)
        self.material.setdefault("roughness", 0.55)
        self.material.setdefault("emissive", "#000000")
        self.material.setdefault("texture", "")
        root = QVBoxLayout(self)
        form = QFormLayout()
        self.name = QLineEdit(self.material["name"])
        form.addRow("Material Name", self.name)
        self.base = QPushButton(self.material["base_color"])
        self.base.clicked.connect(lambda: self._color("base_color", self.base))
        form.addRow("Base Color", self.base)
        self.emissive = QPushButton(self.material["emissive"])
        self.emissive.clicked.connect(lambda: self._color("emissive", self.emissive))
        form.addRow("Emissive", self.emissive)
        self.metal = self._slider_spin(self.material["metallic"])
        self.rough = self._slider_spin(self.material["roughness"])
        form.addRow("Metallic", self.metal)
        form.addRow("Roughness", self.rough)
        texture_row = QHBoxLayout()
        self.texture = QLineEdit(self.material["texture"])
        browse = QPushButton("Browse…")
        browse.clicked.connect(self._browse_texture)
        texture_row.addWidget(self.texture, 1)
        texture_row.addWidget(browse)
        form.addRow("Texture", texture_row)
        root.addLayout(form)
        preview = QGroupBox("Material Preview")
        pv = QVBoxLayout(preview)
        self.swatch = QLabel("FX3 MATERIAL")
        self.swatch.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self.swatch.setMinimumHeight(150)
        pv.addWidget(self.swatch)
        root.addWidget(preview)
        buttons = QHBoxLayout()
        apply = QPushButton("Apply")
        apply.clicked.connect(self.apply)
        close = QPushButton("Close")
        close.clicked.connect(self.close)
        buttons.addStretch(1)
        buttons.addWidget(apply)
        buttons.addWidget(close)
        root.addLayout(buttons)
        self._refresh()

    def _slider_spin(self, value):
        spin = QDoubleSpinBox()
        spin.setRange(0, 1)
        spin.setSingleStep(0.05)
        spin.setDecimals(3)
        spin.setValue(float(value))
        spin.valueChanged.connect(self._refresh)
        return spin

    def _color(self, key, button):
        color = QColorDialog.getColor(QColor(self.material[key]), self)
        if color.isValid():
            self.material[key] = color.name()
            button.setText(color.name())
            self._refresh()

    def _browse_texture(self):
        path, _ = QFileDialog.getOpenFileName(self, "Select Texture", "", "Images (*.png *.jpg *.jpeg *.tga *.dds)")
        if path:
            self.texture.setText(path)
            self._refresh()

    def _refresh(self):
        base = self.material.get("base_color", "#8aa4c8")
        self.swatch.setStyleSheet(f"background:{base};color:#ffffff;font-weight:700;border:1px solid #607080;")
        self.swatch.setText(f"{self.name.text()}\nMetallic {self.metal.value():.2f}  •  Roughness {self.rough.value():.2f}")

    def apply(self):
        self.material.update({"name": self.name.text().strip() or "Material",
            "base_color": self.base.text(), "emissive": self.emissive.text(),
            "metallic": self.metal.value(), "roughness": self.rough.value(), "texture": self.texture.text()})
        self.materialChanged.emit(dict(self.material))
        self.accept()


class ScriptWorkbench(QDialog):
    scriptSaved = Signal(str)

    TEMPLATE = """using XWe;

public class NewBehaviour : XWeBehaviour
{
    public override void OnStart()
    {
        Log.Info("Behaviour started");
    }

    public override void OnUpdate(float deltaTime)
    {
        // Update game logic here.
    }

    public override void OnDestroy()
    {
        Log.Info("Behaviour destroyed");
    }
}
"""

    def __init__(self, filename=None, parent=None):
        super().__init__(parent)
        self.setWindowTitle("FX3 C# Script Workbench")
        self.resize(820, 620)
        self.filename = pathlib.Path(filename) if filename else None
        root = QVBoxLayout(self)
        toolbar = QHBoxLayout()
        self.path_label = QLabel(str(self.filename) if self.filename else "Unsaved C# script")
        open_btn = QPushButton("Open")
        open_btn.clicked.connect(self.open_file)
        save_btn = QPushButton("Save")
        save_btn.clicked.connect(self.save_file)
        toolbar.addWidget(self.path_label, 1)
        toolbar.addWidget(open_btn)
        toolbar.addWidget(save_btn)
        root.addLayout(toolbar)
        self.editor = QPlainTextEdit()
        self.editor.setFont(QFont("Consolas", 10))
        self.editor.setTabStopDistance(32)
        self.editor.setPlainText(self.filename.read_text(encoding="utf-8") if self.filename and self.filename.exists() else self.TEMPLATE)
        root.addWidget(self.editor, 1)
        self.status = QLabel("C# source editor — compilation/runtime integration pending")
        root.addWidget(self.status)

    def open_file(self):
        path, _ = QFileDialog.getOpenFileName(self, "Open C# Script", "", "C# Files (*.cs)")
        if path:
            self.filename = pathlib.Path(path)
            self.editor.setPlainText(self.filename.read_text(encoding="utf-8"))
            self.path_label.setText(str(self.filename))

    def save_file(self):
        path = self.filename
        if path is None:
            chosen, _ = QFileDialog.getSaveFileName(self, "Save C# Script", "NewBehaviour.cs", "C# Files (*.cs)")
            if not chosen: return
            path = pathlib.Path(chosen)
            if path.suffix.lower() != ".cs": path = path.with_suffix(".cs")
        try:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(self.editor.toPlainText(), encoding="utf-8")
            self.filename = path
            self.path_label.setText(str(path))
            self.status.setText("Saved. Mono compilation is not connected yet.")
            self.scriptSaved.emit(str(path))
        except OSError as exc:
            QMessageBox.critical(self, "Save Script Failed", str(exc))


class PhysicsWorkbench(QDialog):
    settingsChanged = Signal(dict)

    def __init__(self, settings=None, parent=None):
        super().__init__(parent)
        self.setWindowTitle("FX3 Physics Settings")
        self.resize(440, 360)
        data = dict(settings or {})
        root = QVBoxLayout(self)
        form = QFormLayout()
        self.gravity = []
        gravity = data.get("gravity", [0.0, -9.81, 0.0])
        for axis, value in zip("XYZ", gravity):
            spin = QDoubleSpinBox()
            spin.setRange(-1000, 1000)
            spin.setDecimals(3)
            spin.setValue(float(value))
            spin.setPrefix(axis + " ")
            self.gravity.append(spin)
            form.addRow(f"Gravity {axis}", spin)
        self.fixed = QDoubleSpinBox()
        self.fixed.setRange(1, 240)
        self.fixed.setValue(float(data.get("fixed_hz", 60)))
        form.addRow("Fixed Update (Hz)", self.fixed)
        self.substeps = QSpinBox()
        self.substeps.setRange(1, 32)
        self.substeps.setValue(int(data.get("substeps", 4)))
        form.addRow("Solver Substeps", self.substeps)
        self.sleep = QCheckBox("Allow rigid body sleeping")
        self.sleep.setChecked(bool(data.get("allow_sleep", True)))
        form.addRow(self.sleep)
        self.backend = QComboBox()
        self.backend.addItem("GPU — Direct3D 12 compute", "GPU_D3D12")
        self.backend.addItem("CPU fallback", "CPU")
        self.backend.setCurrentIndex(max(0, self.backend.findData(data.get("physics_backend", "GPU_D3D12"))))
        form.addRow("Simulation Backend", self.backend)
        self.cpu_fallback = QCheckBox("Allow CPU fallback if GPU compute is unavailable")
        self.cpu_fallback.setChecked(bool(data.get("physics_cpu_fallback", True)))
        form.addRow(self.cpu_fallback)
        self.max_bodies = QSpinBox()
        self.max_bodies.setRange(128, 1_000_000)
        self.max_bodies.setSingleStep(128)
        self.max_bodies.setValue(int(data.get("physics_max_bodies", 4096)))
        form.addRow("Maximum Bodies (target)", self.max_bodies)
        root.addLayout(form)
        note = QLabel("Settings are saved to the FX3 project descriptor. GPU_D3D12 is the selected target, not a claim that the native GPU rigid-body solver is implemented yet.")
        note.setWordWrap(True)
        root.addWidget(note)
        buttons = QHBoxLayout()
        apply = QPushButton("Apply")
        apply.clicked.connect(self.apply)
        buttons.addStretch(1)
        buttons.addWidget(apply)
        root.addLayout(buttons)

    def apply(self):
        self.settingsChanged.emit({"physics_gravity": [s.value() for s in self.gravity],
            "physics_fixed_hz": int(self.fixed.value()), "physics_substeps": self.substeps.value(),
            "physics_allow_sleep": self.sleep.isChecked(),
            "physics_backend": self.backend.currentData(),
            "physics_cpu_fallback": self.cpu_fallback.isChecked(),
            "physics_max_bodies": self.max_bodies.value()})
        self.accept()


class ProjectSettingsDialog(QDialog):
    settingsChanged = Signal(dict)

    def __init__(self, settings=None, parent=None):
        super().__init__(parent)
        self.setWindowTitle("Project Settings")
        self.resize(500, 480)
        data = dict(settings or {})
        root = QVBoxLayout(self)
        form = QFormLayout()
        self.name = QLineEdit(data.get("name", "FX3 Project"))
        self.startup = QLineEdit(data.get("startup_scene", "Scenes/Main.fx3scene"))
        self.renderer = QComboBox()
        self.renderer.addItems(["DirectX12", "Vulkan (planned)", "Null"])
        self.renderer.setCurrentText(data.get("renderer", "DirectX12"))
        self.backend = QComboBox()
        self.backend.addItems(["Mono", "None"])
        self.backend.setCurrentText(data.get("scripting_backend", "Mono"))
        self.width = QSpinBox()
        self.width.setRange(320, 7680)
        self.width.setValue(int(data.get("window_width", 1280)))
        self.height = QSpinBox()
        self.height.setRange(240, 4320)
        self.height.setValue(int(data.get("window_height", 720)))
        self.vsync = QCheckBox("Enable VSync")
        self.vsync.setChecked(bool(data.get("vsync", True)))
        self.frame_generation = QCheckBox("Enable AMD FidelityFX Super Resolution Frame Generation")
        self.frame_generation.setChecked(bool(data.get("frame_generation_enabled", False)))
        self.frame_generation_api = QComboBox()
        self.frame_generation_api.addItem("Auto (SDK selects compatible implementation)", "AUTO")
        self.frame_generation_api.addItem("FSR 3.1.x compatibility path", "FSR3")
        self.frame_generation_api.setCurrentIndex(max(0, self.frame_generation_api.findData(data.get("frame_generation_api", "AUTO"))))
        self.frame_generation_pacing = QComboBox()
        self.frame_generation_pacing.addItem("AMD FSR swapchain integration", "SWAPCHAIN")
        self.frame_generation_pacing.addItem("Manual frame interpolation (future path)", "MANUAL")
        self.frame_generation_pacing.setCurrentIndex(max(0, self.frame_generation_pacing.findData(data.get("frame_generation_pacing", "SWAPCHAIN"))))
        form.addRow("Project Name", self.name)
        form.addRow("Startup Scene", self.startup)
        form.addRow("Renderer", self.renderer)
        form.addRow("C# Runtime", self.backend)
        form.addRow("Window Width", self.width)
        form.addRow("Window Height", self.height)
        form.addRow(self.vsync)
        form.addRow("AMD Frame Generation", self.frame_generation)
        form.addRow("FSR API Path", self.frame_generation_api)
        form.addRow("Presentation", self.frame_generation_pacing)
        root.addLayout(form)
        note = QLabel("AMD FSR is opt-in. The editor stores this project choice; native FSR SDK loading, motion/depth inputs, dispatch and swapchain pacing still require renderer integration. Selecting Mono records the intended backend; it does not install or activate Mono by itself.")
        note.setWordWrap(True)
        root.addWidget(note)
        apply = QPushButton("Apply Settings")
        apply.clicked.connect(self.apply)
        root.addWidget(apply)

    def apply(self):
        self.settingsChanged.emit({"name": self.name.text(), "startup_scene": self.startup.text(),
            "renderer": self.renderer.currentText(), "scripting_backend": self.backend.currentText(),
            "window_width": self.width.value(), "window_height": self.height.value(),
            "vsync": self.vsync.isChecked(), "frame_generation_enabled": self.frame_generation.isChecked(),
            "frame_generation_provider": "AMD_FSR",
            "frame_generation_api": self.frame_generation_api.currentData(),
            "frame_generation_pacing": self.frame_generation_pacing.currentData()})
        self.accept()


class ActorComponentEditor(QDialog):
    """Edit generic component metadata without pretending to execute native systems."""
    componentApplied = Signal(str, dict)

    def __init__(self, actor_name, component_kind, properties=None, parent=None):
        super().__init__(parent)
        self.setWindowTitle(f"{actor_name} — {component_kind}")
        self.resize(480, 380)
        self.actor_name = actor_name
        self.component_kind = component_kind
        self.properties = dict(properties or {})
        root = QVBoxLayout(self)
        root.addWidget(QLabel(f"Component: {component_kind}"))
        self.table = QTableWidget(0, 2)
        self.table.setHorizontalHeaderLabels(["Property", "Value"])
        for key, value in self.properties.items():
            row = self.table.rowCount()
            self.table.insertRow(row)
            self.table.setItem(row, 0, QTableWidgetItem(str(key)))
            self.table.setItem(row, 1, QTableWidgetItem(str(value)))
        root.addWidget(self.table, 1)
        add = QPushButton("Add Property")
        add.clicked.connect(self.add_property)
        apply = QPushButton("Apply")
        apply.clicked.connect(self.apply)
        row = QHBoxLayout()
        row.addWidget(add)
        row.addStretch(1)
        row.addWidget(apply)
        root.addLayout(row)

    def add_property(self):
        row = self.table.rowCount()
        self.table.insertRow(row)
        self.table.setItem(row, 0, QTableWidgetItem("NewProperty"))
        self.table.setItem(row, 1, QTableWidgetItem("0"))

    def apply(self):
        result = {}
        for row in range(self.table.rowCount()):
            key = self.table.item(row, 0)
            value = self.table.item(row, 1)
            if key and key.text().strip():
                result[key.text().strip()] = value.text() if value else ""
        self.componentApplied.emit(self.component_kind, result)
        self.accept()

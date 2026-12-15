"""FX3 Editor 0.4.5 — UE-inspired desktop editor shell."""
from __future__ import annotations

import json
import pathlib
import subprocess
import sys

# Support both the documented package launch and direct execution of this file.
# Without this bootstrap, running main.py by path fails on its relative imports.
if not __package__:
    _repo_root = pathlib.Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(_repo_root))
    __package__ = "editor.ue_style"
from PySide6.QtCore import Qt
from PySide6.QtGui import QAction, QKeySequence
from PySide6.QtWidgets import (
    QApplication, QMainWindow, QWidget, QVBoxLayout, QHBoxLayout, QDockWidget,
    QFileDialog, QMessageBox, QToolBar, QPushButton, QLabel, QSplitter, QMenu,
    QStatusBar, QInputDialog
)
from .model import SceneDocument, SceneObject, AddObjectCommand, DeleteObjectCommand, CommandStack, scan_assets
from .native_viewport import EditorViewport
from .panels import OutlinerPanel, InspectorPanel, ConsolePanel, ContentBrowserPanel
from .project import ProjectManager
from .tool_windows import MaterialLab, ScriptWorkbench, PhysicsWorkbench, ProjectSettingsDialog
from .material_library import MaterialLibraryDialog
from .texture_object_editors import TextureEditor, ObjectEditor
from .workspace_panels import (
    PlaceActorsPanel, WorldSettingsPanel, LayersPanel, AssetDetailsPanel,
    StatisticsPanel, WorkspaceCommandPanel, ViewportToolbar
)


STYLE = """
QMainWindow,QWidget { background:#202328; color:#d7dbe0; selection-background-color:#315b83; selection-color:#fff; }
QMenuBar { background:#17191d; color:#d7dbe0; border-bottom:1px solid #34383e; padding:2px; }
QMenuBar::item { padding:5px 9px; background:transparent; }
QMenuBar::item:selected,QMenu::item:selected { background:#315b83; }
QMenu { background:#25292f; color:#d7dbe0; border:1px solid #454b54; }
QMenu::item { padding:5px 24px 5px 22px; }
QToolBar { background:#191c20; border:0; border-bottom:1px solid #34383e; spacing:4px; padding:4px; }
QToolButton { background:transparent; border:1px solid transparent; padding:5px 8px; }
QToolButton:hover { background:#30363d; border:1px solid #454c55; }
QToolButton:pressed,QToolButton:checked { background:#29465f; border:1px solid #3d6b91; }
QDockWidget { border:1px solid #34383e; }
QDockWidget::title { background:#292d33; text-align:left; padding:7px 9px; border-bottom:1px solid #3b4149; font-weight:600; }
QTabWidget::pane { border:1px solid #34383e; top:-1px; }
QTabBar::tab { background:#25292e; color:#aeb5bd; padding:7px 12px; border:1px solid #34383e; }
QTabBar::tab:selected { background:#30353c; color:#f1f3f5; border-bottom:2px solid #4b91c8; }
QTabBar::tab:hover:!selected { background:#2c3137; }
QLineEdit,QComboBox,QDoubleSpinBox,QSpinBox,QTreeWidget,QTreeView,QPlainTextEdit,QListWidget { background:#171a1e; color:#d7dbe0; border:1px solid #383e45; padding:4px; }
QLineEdit:focus,QComboBox:focus,QDoubleSpinBox:focus { border:1px solid #4b91c8; }
QTreeWidget,QTreeView,QListWidget { alternate-background-color:#1c2024; show-decoration-selected:1; }
QHeaderView::section { background:#292d33; color:#cbd1d8; padding:5px; border:0; border-right:1px solid #3a4047; }
QPushButton { background:#30363d; border:1px solid #454c55; padding:6px 10px; border-radius:2px; }
QPushButton:hover { background:#3a424b; border-color:#59636e; }
QPushButton:pressed { background:#29465f; }
QStatusBar { background:#171a1e; color:#aeb5bd; border-top:1px solid #34383e; }
QSplitter::handle { background:#34383e; }
QToolTip { background:#292d33; color:#e7eaee; border:1px solid #4a515a; padding:4px; }
"""


class FX3Editor(QMainWindow):
    def __init__(self):
        super().__init__()
        self.scene = SceneDocument()
        self.selected_id = None
        self.project_dir = pathlib.Path(__file__).resolve().parents[2]
        self.project = ProjectManager()
        self.commands = CommandStack(self._command_changed)
        self.setWindowTitle("XWE Editor 0.5.8_s")
        self.resize(1600, 980)
        self._create_panels()
        self._create_actions()
        self._create_layout()
        self._connect()
        self.refresh_all()
        self.log("XWE Editor 0.5.8_s initialized")
        self.viewport.runtimeError.connect(lambda message: self.log(message, "ERROR"))

    def log(self, message, level="INFO"):
        self.console.write(message, level)

    def _create_panels(self):
        self.outliner = OutlinerPanel()
        self.inspector = InspectorPanel()
        self.console = ConsolePanel()
        self.content = ContentBrowserPanel()
        self.viewport = EditorViewport(self.scene)
        self.place_actors = PlaceActorsPanel()
        self.world_settings = WorldSettingsPanel()
        self.layers = LayersPanel()
        self.asset_details = AssetDetailsPanel()
        self.statistics = StatisticsPanel()
        self.command_palette = WorkspaceCommandPanel()
        self.viewport_tools = ViewportToolbar()

    def _dock(self, title, widget, area):
        dock = QDockWidget(title, self)
        dock.setObjectName(title.replace(" ", "") + "Dock")
        dock.setWidget(widget)
        dock.setFeatures(QDockWidget.DockWidgetFeature.DockWidgetMovable |
                         QDockWidget.DockWidgetFeature.DockWidgetFloatable |
                         QDockWidget.DockWidgetFeature.DockWidgetClosable)
        self.addDockWidget(area, dock)
        return dock

    def _create_layout(self):
        self.setCentralWidget(self.viewport)
        outliner = self._dock("World Outliner", self.outliner, Qt.DockWidgetArea.LeftDockWidgetArea)
        place = self._dock("Place Actors", self.place_actors, Qt.DockWidgetArea.LeftDockWidgetArea)
        layers = self._dock("Layers", self.layers, Qt.DockWidgetArea.LeftDockWidgetArea)
        self.tabifyDockWidget(outliner, place)
        self.tabifyDockWidget(outliner, layers)
        details = self._dock("Details", self.inspector, Qt.DockWidgetArea.RightDockWidgetArea)
        world = self._dock("World Settings", self.world_settings, Qt.DockWidgetArea.RightDockWidgetArea)
        self.tabifyDockWidget(details, world)
        content = self._dock("Content Browser", self.content, Qt.DockWidgetArea.BottomDockWidgetArea)
        output = self._dock("Output Log", self.console, Qt.DockWidgetArea.BottomDockWidgetArea)
        asset_details = self._dock("Asset Details", self.asset_details, Qt.DockWidgetArea.BottomDockWidgetArea)
        stats = self._dock("Statistics", self.statistics, Qt.DockWidgetArea.BottomDockWidgetArea)
        palette = self._dock("Command Palette", self.command_palette, Qt.DockWidgetArea.BottomDockWidgetArea)
        self.tabifyDockWidget(content, output)
        self.tabifyDockWidget(content, asset_details)
        self.tabifyDockWidget(content, stats)
        self.tabifyDockWidget(content, palette)
        palette.hide()
        self._dock("Viewport Controls", self.viewport_tools, Qt.DockWidgetArea.TopDockWidgetArea)
        content.raise_()
        for dock_name in ("Place Actors", "World Outliner", "Details", "World Settings",
                          "Layers", "Content Browser", "Asset Details", "Output Log",
                          "Statistics", "Viewport Controls", "Command Palette"):
            dock = self.findChild(QDockWidget, dock_name.replace(" ", "") + "Dock")
            if dock:
                self.window_menu.addAction(dock.toggleViewAction())
        self.statusBar().showMessage("Ready")

    def _action(self, menu, title, shortcut, callback):
        action = QAction(title, self)
        if shortcut: action.setShortcut(QKeySequence(shortcut))
        action.triggered.connect(callback)
        menu.addAction(action)
        return action

    def _create_actions(self):
        bar = self.menuBar()
        file_menu = bar.addMenu("&File")
        self._action(file_menu, "New Scene", "Ctrl+N", self.new_scene)
        self._action(file_menu, "Open Scene…", "Ctrl+O", self.open_scene)
        self._action(file_menu, "Save Scene", "Ctrl+S", self.save_scene)
        self._action(file_menu, "Save Scene As…", "Ctrl+Shift+S", lambda: self.save_scene(True))
        file_menu.addSeparator()
        self._action(file_menu, "Open Project Folder…", "", self.open_project)
        self._action(file_menu, "Exit", "Alt+F4", self.close)
        edit_menu = bar.addMenu("&Edit")
        self.undo_action = self._action(edit_menu, "Undo", "Ctrl+Z", self.undo)
        self.redo_action = self._action(edit_menu, "Redo", "Ctrl+Y", self.redo)
        self._action(edit_menu, "Duplicate Actor", "Ctrl+D", self.duplicate_selected)
        self._action(edit_menu, "Delete Actor", "Delete", self.delete_selected)
        actor_menu = bar.addMenu("&Actor")
        for label, kind in [("Add Empty Actor", "Empty"), ("Add Cube", "StaticMesh"),
                            ("Add Camera", "Camera"), ("Add Directional Light", "DirectionalLight"),
                            ("Add Point Light", "PointLight"), ("Add Spot Light", "SpotLight")]:
            self._action(actor_menu, label, "", lambda _checked=False, k=kind: self.add_actor(k))
        for primitive in ("Sphere", "Plane", "Cylinder", "Cone"):
            self._action(actor_menu, "Add " + primitive, "",
                         lambda _checked=False, p=primitive: self.add_primitive(p))
        view_menu = bar.addMenu("&View")
        self._action(view_menu, "Reset Viewport Camera", "F", self.viewport.reset_camera)
        self._action(view_menu, "Refresh Content Browser", "F5", self.content.refresh)
        self.window_menu = bar.addMenu("&Window")
        tools_menu = bar.addMenu("&Tools")
        self._action(tools_menu, "Validate Scene", "", self.validate_scene)
        self._action(tools_menu, "Open Scene Folder", "", self.open_scene_folder)
        self._action(tools_menu, "Open Project in VS Code", "Ctrl+Alt+E", self.open_code_editor)
        self._action(tools_menu, "C# Script Workbench", "", self.open_script_workbench)
        self._action(tools_menu, "Physics Settings", "", self.open_physics_settings)
        self._action(tools_menu, "Project Settings", "", self.open_project_settings)
        self._action(tools_menu, "Material Lab", "", self.open_material_lab)
        self._action(tools_menu, "Material & Texture Library…", "", self.open_material_library)
        self._action(tools_menu, "PNG Texture Editor…", "", self.open_texture_editor)
        self._action(tools_menu, "OBJ Object Editor…", "", self.open_object_editor)
        self._action(tools_menu, "Command Palette…", "Ctrl+Shift+P", self.open_command_palette)

        toolbar = QToolBar("Main Toolbar")
        toolbar.setMovable(False)
        self.addToolBar(toolbar)
        for text, callback in [("Save", self.save_scene), ("Undo", self.undo), ("Redo", self.redo),
                               ("Add Actor", self.add_actor_dialog), ("Play", self.play),
                               ("Pause", self.pause), ("Stop", self.stop)]:
            button = QPushButton(text)
            button.clicked.connect(callback)
            toolbar.addWidget(button)
        toolbar.addSeparator()
        toolbar.addWidget(QLabel("  XWE ENGINE  •  0.5.8_s  "))

    def _connect(self):
        self.outliner.selectionChanged.connect(self.select_actor)
        self.outliner.renameRequested.connect(self.outliner_command)
        self.inspector.propertyEdited.connect(self.edit_property)
        self.inspector.renameEdited.connect(self.rename_actor)
        self.viewport.objectPicked.connect(self.select_actor)
        self.content.assetActivated.connect(self.open_asset)
        self.content.tree.selectionModel().selectionChanged.connect(self._asset_selection_changed)
        self.place_actors.actorRequested.connect(self.add_actor)
        self.layers.selectionRequested.connect(self.select_actor)
        self.layers.visibilityRequested.connect(self.set_actor_visibility)
        self.world_settings.settingsChanged.connect(lambda data: self.log(f"World settings updated: {data}"))
        self.command_palette.commandRequested.connect(self._run_workspace_command)
        self.viewport_tools.optionChanged.connect(self._viewport_option_changed)
        self.viewport_tools.camera.currentTextChanged.connect(self.viewport.set_camera_view)
        self.scene.dirty = False

    def _command_changed(self):
        self.undo_action.setEnabled(self.commands.can_undo)
        self.redo_action.setEnabled(self.commands.can_redo)
        self.refresh_all()

    def refresh_all(self):
        self.outliner.set_scene(self.scene)
        self.outliner.refresh(self.selected_id)
        self.inspector.bind(self.scene.find(self.selected_id))
        self.viewport.set_scene(self.scene)
        self.viewport.set_selection(self.selected_id)
        self.layers.set_scene(self.scene)
        self.statistics.update_scene(self.scene, self.selected_id, len(scan_assets(self.project_dir)))
        name = self.scene.path.name if self.scene.path else "Untitled"
        self.setWindowTitle(f"XWE Editor 0.5.8_s — {name}{' *' if self.scene.dirty else ''}")
        self.statusBar().showMessage(f"{len(self.scene.objects)} actors | {'Modified' if self.scene.dirty else 'Saved'}")

    def select_actor(self, object_id):
        self.selected_id = object_id or None
        self.inspector.bind(self.scene.find(self.selected_id))
        self.viewport.set_selection(self.selected_id)
        self.outliner.refresh(self.selected_id)

    def add_actor(self, kind="StaticMesh"):
        defaults = {"StaticMesh": "Cube", "Empty": "Empty Actor", "Camera": "Camera",
                    "DirectionalLight": "Directional Light", "PointLight": "Point Light", "SpotLight": "Spot Light"}
        obj = SceneObject(name=defaults.get(kind, kind), kind=kind)
        self.commands.push(AddObjectCommand(self.scene, obj))
        self.selected_id = obj.id
        self.refresh_all()
        self.log(f"Added actor: {obj.name}")

    def add_primitive(self, primitive):
        obj = SceneObject(name=primitive, kind="StaticMesh", mesh="builtin://" + primitive.lower())
        self.commands.push(AddObjectCommand(self.scene, obj))
        self.selected_id = obj.id
        self.refresh_all()
        self.log(f"Added primitive mesh: {primitive}")

    def add_actor_dialog(self):
        kind, ok = QInputDialog.getItem(self, "Add Actor", "Actor type:", 
            ["StaticMesh", "Empty", "Camera", "DirectionalLight", "PointLight", "SpotLight"], 0, False)
        if ok: self.add_actor(kind)

    def outliner_command(self, object_id, command):
        if command == "__delete__":
            self.selected_id = object_id
            self.delete_selected()
        elif command == "__duplicate__":
            obj = self.scene.duplicate(object_id)
            if obj:
                self.selected_id = obj.id
                self.refresh_all()
                self.log(f"Duplicated actor: {obj.name}")

    def delete_selected(self):
        obj = self.scene.find(self.selected_id)
        if not obj: return
        self.commands.push(DeleteObjectCommand(self.scene, obj.id))
        self.selected_id = None
        self.log(f"Deleted actor: {obj.name}")

    def duplicate_selected(self):
        obj = self.scene.duplicate(self.selected_id) if self.selected_id else None
        if obj:
            self.selected_id = obj.id
            self.refresh_all()
            self.log(f"Duplicated actor: {obj.name}")

    def rename_actor(self, object_id, name):
        obj = self.scene.find(object_id)
        if obj and name.strip():
            obj.name = name.strip()
            self.scene.dirty = True
            self.refresh_all()

    def edit_property(self, object_id, key, value):
        obj = self.scene.find(object_id)
        if not obj: return
        if key in ("position", "rotation", "scale"):
            setattr(obj, key, list(value))
        elif key == "kind":
            obj.kind = value
        elif key == "mesh":
            obj.mesh = str(value)
            for component in obj.components:
                if component.kind == "StaticMeshRenderer":
                    component.properties["mesh"] = obj.mesh
        elif key.startswith("material."):
            obj.material[key.split(".", 1)[1]] = value
        elif key == "add_component":
            from .model import Component
            if not any(c.kind == value for c in obj.components):
                obj.components.append(Component(value))
        self.scene.dirty = True
        self.viewport.update()
        self.statusBar().showMessage("Actor properties modified")

    def undo(self):
        if self.commands.undo(): self.log("Undo")
    def redo(self):
        if self.commands.redo(): self.log("Redo")

    def new_scene(self):
        if not self._confirm_discard(): return
        self.scene.new()
        self.selected_id = None
        self.commands = CommandStack(self._command_changed)
        self.refresh_all()
        self.log("New scene created")

    def open_scene(self):
        if not self._confirm_discard(): return
        path, _ = QFileDialog.getOpenFileName(self, "Open FX3 Scene", str(self.project_dir),
                                               "XWE World Scene (*.xweworldscene);;Legacy FX3 Scene (*.fx3scene);;JSON (*.json)")
        if not path: return
        try:
            self.scene.load(path)
            self.selected_id = None
            self.commands = CommandStack(self._command_changed)
            self.refresh_all()
            self.log(f"Loaded scene: {path}")
        except Exception as exc:
            QMessageBox.critical(self, "Open Scene Failed", str(exc))
            self.log(str(exc), "ERROR")

    def save_scene(self, save_as=False):
        path = self.scene.path
        if save_as or path is None:
            chosen, _ = QFileDialog.getSaveFileName(self, "Save FX3 Scene",
                str(self.project_dir / "Main.xweworldscene"), "XWE World Scene (*.xweworldscene);;Legacy FX3 Scene (*.fx3scene)")
            if not chosen: return False
            path = pathlib.Path(chosen)
            if path.suffix.lower() not in (".xweworldscene", ".fx3scene"): path = path.with_suffix(".xweworldscene")
        try:
            self.scene.save(path)
            self.refresh_all()
            self.log(f"Saved scene: {path}")
            return True
        except Exception as exc:
            QMessageBox.critical(self, "Save Scene Failed", str(exc))
            self.log(str(exc), "ERROR")
            return False

    def _confirm_discard(self):
        if not self.scene.dirty: return True
        answer = QMessageBox.question(self, "Unsaved Changes", "Save changes before continuing?",
            QMessageBox.StandardButton.Save | QMessageBox.StandardButton.Discard | QMessageBox.StandardButton.Cancel)
        if answer == QMessageBox.StandardButton.Cancel: return False
        if answer == QMessageBox.StandardButton.Save: return self.save_scene()
        return True

    def validate_scene(self):
        try:
            self.scene.validate()
            self.log(f"Scene valid: {len(self.scene.objects)} actors")
            QMessageBox.information(self, "Scene Validation", "Scene data is valid.")
        except Exception as exc:
            self.log(str(exc), "ERROR")
            QMessageBox.critical(self, "Scene Validation", str(exc))

    def _viewport_option_changed(self, key, enabled):
        if key == "grid":
            self.viewport.show_grid = enabled
            self.viewport.update()
        elif key == "axes":
            self.viewport.show_axes = enabled
            self.viewport.update()
        elif key == "stats":
            dock = self.findChild(QDockWidget, "StatisticsDock")
            if dock:
                dock.setVisible(enabled)
        self.log(f"Viewport {key}: {'enabled' if enabled else 'disabled'}")

    def set_actor_visibility(self, object_id, visible):
        obj = self.scene.find(object_id)
        if obj:
            obj.visible = bool(visible)
            self.scene.dirty = True
            self.refresh_all()

    def _asset_selection_changed(self, selected, _deselected):
        indexes = selected.indexes()
        if indexes:
            self.asset_details.inspect(self.content.model.filePath(indexes[0]))

    def open_command_palette(self):
        self.command_palette.search.clear()
        dock = self.findChild(QDockWidget, "CommandPaletteDock")
        if dock:
            dock.show()
            dock.raise_()
        self.command_palette.search.setFocus()

    def _run_workspace_command(self, command):
        actions = {
            "save": self.save_scene, "add_actor": self.add_actor_dialog,
            "validate": self.validate_scene, "reset_view": self.viewport.reset_camera,
            "refresh_assets": self.content.refresh, "open_project": self.open_project,
            "world_settings": lambda: self.findChild(QDockWidget, "WorldSettingsDock").raise_(),
            "project_settings": self.open_project_settings,
        }
        action = actions.get(command)
        if action:
            action()

    def open_texture_editor(self):
        dlg = TextureEditor(parent=self)
        dlg.exec()

    def open_object_editor(self):
        dlg = ObjectEditor(parent=self)
        dlg.exec()

    def open_project(self):
        path = QFileDialog.getExistingDirectory(self, "Open Project Folder", str(self.project_dir))
        if not path:
            return
        try:
            self.project_dir = self.project.open(path)
            self.content.set_root(self.project_dir)
            self.log(f"Project folder opened: {self.project_dir}")
            if self.project.descriptor and self.project.descriptor.exists():
                self.log(f"Project settings loaded: {self.project.descriptor}")
            else:
                self.log("No .fx3proj descriptor yet; it will be created when project settings are saved.", "WARN")
        except Exception as exc:
            QMessageBox.critical(self, "Open Project Failed", str(exc))
            self.log(f"Open project failed: {exc}", "ERROR")

    def open_code_editor(self):
        try:
            subprocess.Popen(["code", "-r", str(self.project_dir)])
            self.log(f"Opening workspace in VS Code: {self.project_dir}")
        except FileNotFoundError:
            QMessageBox.warning(
                self, "VS Code CLI Not Found",
                "Install VS Code and enable its 'code' command in PATH.\n"
                "Then install FX3 Project Tools once; it activates automatically for FX3 workspaces."
            )
            self.log("VS Code command 'code' was not found in PATH.", "WARN")

    def open_scene_folder(self):
        folder = self.scene.path.parent if self.scene.path else self.project_dir
        import os
        os.startfile(str(folder)) if sys.platform == "win32" else self.log(f"Scene folder: {folder}")

    def open_asset(self, path):
        self.log(f"Selected asset: {path}")
        suffix = pathlib.Path(path).suffix.lower()
        if suffix in (".xweworldscene", ".fx3scene", ".json"):
            try:
                self.scene.load(path)
                self.selected_id = None
                self.refresh_all()
            except Exception as exc:
                self.log(f"Could not open asset: {exc}", "ERROR")
        elif suffix == ".fx3mat":
            actor = self.scene.find(self.selected_id)
            dialog = MaterialLibraryDialog(self.project_dir, actor.material if actor else None, self)
            dialog._load_path(path)
            def apply_material(material):
                target = self.scene.find(self.selected_id)
                if target:
                    target.material.update(material)
                    self.scene.dirty = True
                    self.refresh_all()
                    self.log(f"Loaded material asset '{material.get('name', 'Material')}' onto {target.name}")
                else:
                    self.log("Select an actor to apply this material asset.", "WARN")
            dialog.materialApplied.connect(apply_material)
            dialog.exec()

    def open_script_workbench(self):
        dialog = ScriptWorkbench(parent=self)
        dialog.scriptSaved.connect(lambda path: self.log(f"C# script saved: {path}"))
        dialog.exec()

    def open_physics_settings(self):
        settings = self.project.settings
        dialog = PhysicsWorkbench({
            "gravity": settings.physics_gravity,
            "fixed_hz": settings.physics_fixed_hz,
            "substeps": settings.physics_substeps,
            "allow_sleep": settings.physics_allow_sleep,
            "physics_backend": settings.physics_backend,
            "physics_cpu_fallback": settings.physics_cpu_fallback,
            "physics_max_bodies": settings.physics_max_bodies,
        }, self)
        def apply_physics(values):
            for key, value in values.items():
                if hasattr(settings, key):
                    setattr(settings, key, value)
            self._save_project_settings()
            self.log(f"Physics project settings updated: {values}")
        dialog.settingsChanged.connect(apply_physics)
        dialog.exec()

    def _save_project_settings(self):
        if not self.project.root:
            self.log("Open a project folder before saving project settings.", "WARN")
            return False
        try:
            descriptor = self.project.save()
            self.log(f"Project settings saved: {descriptor}")
            return True
        except Exception as exc:
            self.log(f"Could not save project settings: {exc}", "ERROR")
            QMessageBox.critical(self, "Save Project Settings Failed", str(exc))
            return False

    def open_project_settings(self):
        dialog = ProjectSettingsDialog(self.project.settings.__dict__, self)
        def apply_settings(values):
            for key, value in values.items():
                if hasattr(self.project.settings, key):
                    setattr(self.project.settings, key, value)
            if self._save_project_settings():
                self.log("Project settings updated and saved.")
            if values.get("frame_generation_enabled"):
                self.log("AMD FSR Frame Generation requested; runtime integration is not active yet.", "WARN")
        dialog.settingsChanged.connect(apply_settings)
        dialog.exec()

    def open_material_lab(self):
        actor = self.scene.find(self.selected_id)
        if not actor:
            self.log("Select an actor before opening Material Lab", "WARN")
            return
        dialog = MaterialLab(actor.material, self)
        def apply_material(material):
            actor.material.update(material)
            self.scene.dirty = True
            self.refresh_all()
            self.log(f"Material applied to {actor.name}")
        dialog.materialChanged.connect(apply_material)
        dialog.exec()

    def open_material_library(self):
        actor = self.scene.find(self.selected_id)
        initial = actor.material if actor else None
        dialog = MaterialLibraryDialog(self.project_dir, initial, self)
        def apply_material(material):
            target = self.scene.find(self.selected_id)
            if not target:
                self.log("Select an actor before applying a material asset.", "WARN")
                return
            target.material.update(material)
            self.scene.dirty = True
            self.refresh_all()
            self.log(f"Material asset '{material.get('name', 'Material')}' applied to {target.name}")
        dialog.materialApplied.connect(apply_material)
        dialog.exec()

    def play(self):
        self.log("Play requested. Engine process integration is not connected yet.", "WARN")
        self.statusBar().showMessage("Play requested — engine runtime integration pending")

    def pause(self):
        self.log("Pause requested. No active engine session.", "WARN")

    def stop(self):
        self.log("Stop requested. No active engine session.", "WARN")

    def closeEvent(self, event):
        if self._confirm_discard(): event.accept()
        else: event.ignore()


def main():
    app = QApplication(sys.argv)
    app.setApplicationName("XWE Editor")
    app.setStyle("Fusion")
    app.setStyleSheet(STYLE)
    window = FX3Editor()
    window.show()
    return app.exec()


if __name__ == "__main__":
    raise SystemExit(main())

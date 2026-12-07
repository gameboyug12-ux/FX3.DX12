"""FX3 project descriptor, folder layout and recent-project helpers."""
from __future__ import annotations

import json
import pathlib
import uuid
from dataclasses import asdict, dataclass, field


PROJECT_FORMAT = "FX3Project"
PROJECT_VERSION = 1


@dataclass
class ProjectSettings:
    name: str = "New FX3 Project"
    startup_scene: str = "Scenes/Main.fx3scene"
    asset_directory: str = "Content"
    script_directory: str = "Scripts"
    target_platform: str = "Windows"
    renderer: str = "DirectX12"
    scripting_backend: str = "Mono"
    window_width: int = 1280
    window_height: int = 720
    vsync: bool = True
    physics_gravity: list[float] = field(default_factory=lambda: [0.0, -9.81, 0.0])
    physics_backend: str = "GPU_D3D12"
    physics_cpu_fallback: bool = True
    physics_fixed_hz: int = 60
    physics_substeps: int = 4
    physics_allow_sleep: bool = True
    physics_max_bodies: int = 4096
    frame_generation_enabled: bool = False
    frame_generation_provider: str = "AMD_FSR"
    frame_generation_api: str = "AUTO"
    frame_generation_pacing: str = "SWAPCHAIN"


class ProjectManager:
    def __init__(self):
        self.root: pathlib.Path | None = None
        self.settings = ProjectSettings()

    @property
    def descriptor(self):
        return self.root / (self.root.name + ".fx3proj") if self.root else None

    def create(self, folder: str | pathlib.Path, name: str):
        root = pathlib.Path(folder).expanduser().resolve()
        root.mkdir(parents=True, exist_ok=True)
        self.root = root
        self.settings = ProjectSettings(name=name.strip() or root.name)
        for directory in ("Content/Models", "Content/Materials", "Content/Textures",
                          "Scenes", "Scripts", "Config", "Build"):
            (root / directory).mkdir(parents=True, exist_ok=True)
        self.ensure_vscode_recommendation(root)
        self.save()
        return root

    def open(self, descriptor_or_folder: str | pathlib.Path):
        path = pathlib.Path(descriptor_or_folder).expanduser().resolve()
        if path.is_dir():
            candidates = sorted(path.glob("*.fx3proj"))
            if not candidates:
                # Opening an existing folder is allowed; the descriptor is
                # created only when the user saves project settings.
                self.root = path
                self.settings = ProjectSettings(name=path.name)
                self.ensure_vscode_recommendation(path)
                return self.root
            path = candidates[0]
        data = json.loads(path.read_text(encoding="utf-8"))
        if data.get("format") != PROJECT_FORMAT or data.get("version") != PROJECT_VERSION:
            raise ValueError("Unsupported FX3 project descriptor")
        self.root = path.parent
        self.settings = ProjectSettings(**data.get("settings", {}))
        self.ensure_vscode_recommendation(self.root)
        return self.root

    @staticmethod
    def ensure_vscode_recommendation(root: str | pathlib.Path):
        """Recommend FX3's workspace extension; VS Code asks before installing."""
        root = pathlib.Path(root)
        vscode_dir = root / ".vscode"
        vscode_dir.mkdir(parents=True, exist_ok=True)
        recommendation = vscode_dir / "extensions.json"
        try:
            data = json.loads(recommendation.read_text(encoding="utf-8")) if recommendation.exists() else {}
            recommendations = data.setdefault("recommendations", [])
            extension_id = "fx3-engine.fx3-project-tools"
            if extension_id not in recommendations:
                recommendations.append(extension_id)
            recommendation.write_text(json.dumps(data, indent=2) + "\\n", encoding="utf-8")
        except (OSError, json.JSONDecodeError, AttributeError, TypeError):
            # Preserve malformed/unwritable user settings rather than blocking project load.
            return False
        return True

    def save(self):
        if not self.root:
            raise ValueError("No project is open")
        self.root.mkdir(parents=True, exist_ok=True)
        path = self.descriptor
        payload = {"format": PROJECT_FORMAT, "version": PROJECT_VERSION,
                   "project_id": str(uuid.uuid5(uuid.NAMESPACE_URL, str(self.root))),
                   "settings": asdict(self.settings)}
        path.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
        return path

    def resolve(self, relative: str):
        if not self.root:
            raise ValueError("No project is open")
        candidate = (self.root / relative).resolve()
        if self.root not in candidate.parents and candidate != self.root:
            raise ValueError("Project path escapes the project directory")
        return candidate

    def startup_scene_path(self):
        return self.resolve(self.settings.startup_scene)

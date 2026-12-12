"""Scene data model, serialization, asset metadata and undoable commands."""
from __future__ import annotations

import json
import math
import pathlib
import uuid
from dataclasses import asdict, dataclass, field
from typing import Any, Callable


SCENE_FORMAT = "XWEWorldScene"
LEGACY_SCENE_FORMAT = "FX3Scene"
SCENE_VERSION = 1
OBJECT_TYPES = ("StaticMesh", "Camera", "DirectionalLight", "PointLight", "SpotLight", "Empty")
COMPONENT_TYPES = ("Transform", "StaticMeshRenderer", "RigidBody", "BoxCollider", "SphereCollider", "Camera", "Light", "AudioSource", "Script")


def _vec3(value: Any, fallback: tuple[float, float, float]) -> list[float]:
    if not isinstance(value, (list, tuple)) or len(value) != 3:
        return list(fallback)
    result = [float(v) for v in value]
    if not all(math.isfinite(v) for v in result):
        raise ValueError("Vector contains a non-finite value")
    return result


@dataclass
class Component:
    kind: str
    enabled: bool = True
    properties: dict[str, Any] = field(default_factory=dict)


@dataclass
class SceneObject:
    id: str = field(default_factory=lambda: str(uuid.uuid4()))
    name: str = "Actor"
    kind: str = "StaticMesh"
    parent_id: str | None = None
    visible: bool = True
    locked: bool = False
    position: list[float] = field(default_factory=lambda: [0.0, 0.0, 0.0])
    rotation: list[float] = field(default_factory=lambda: [0.0, 0.0, 0.0])
    scale: list[float] = field(default_factory=lambda: [1.0, 1.0, 1.0])
    mesh: str = ""
    material: dict[str, Any] = field(default_factory=lambda: {
        "base_color": "#8aa4c8", "metallic": 0.0, "roughness": 0.55, "texture": ""
    })
    components: list[Component] = field(default_factory=list)

    def __post_init__(self):
        self.position = _vec3(self.position, (0, 0, 0))
        self.rotation = _vec3(self.rotation, (0, 0, 0))
        self.scale = _vec3(self.scale, (1, 1, 1))
        if not self.components:
            self.components.append(Component("Transform"))
            if self.kind == "StaticMesh":
                self.components.append(Component("StaticMeshRenderer", properties={"mesh": self.mesh}))
            elif self.kind in ("Camera", "DirectionalLight", "PointLight", "SpotLight"):
                self.components.append(Component(self.kind))

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> "SceneObject":
        components = [Component(**c) for c in data.get("components", [])]
        return cls(
            id=str(data.get("id") or uuid.uuid4()), name=str(data.get("name", "Actor")),
            kind=str(data.get("kind", data.get("type", "StaticMesh"))),
            parent_id=data.get("parent_id"), visible=bool(data.get("visible", True)),
            locked=bool(data.get("locked", False)),
            position=data.get("position", [0, 0, 0]), rotation=data.get("rotation", [0, 0, 0]),
            scale=data.get("scale", [1, 1, 1]), mesh=str(data.get("mesh", "")),
            material=dict(data.get("material") or {}), components=components
        )


class SceneDocument:
    def __init__(self):
        self.objects: list[SceneObject] = []
        self.path: pathlib.Path | None = None
        self.dirty = False
        self.metadata = {"name": "Untitled", "engine_version": "0.5.7_s"}
        self.new()

    def new(self):
        self.objects = [
            SceneObject(name="Main Camera", kind="Camera", position=[0, 4, -8]),
            SceneObject(name="Directional Light", kind="DirectionalLight", rotation=[-45, 30, 0]),
        ]
        self.path = None
        self.dirty = False
        self.metadata["name"] = "Untitled"

    def find(self, object_id: str | None) -> SceneObject | None:
        return next((o for o in self.objects if o.id == object_id), None)

    def add(self, name: str, kind: str = "StaticMesh", parent_id: str | None = None) -> SceneObject:
        if kind not in OBJECT_TYPES:
            kind = "Empty"
        obj = SceneObject(name=name, kind=kind, parent_id=parent_id)
        self.objects.append(obj)
        self.dirty = True
        return obj

    def remove(self, object_id: str) -> list[SceneObject]:
        doomed = {object_id}
        changed = True
        while changed:
            changed = False
            for obj in self.objects:
                if obj.parent_id in doomed and obj.id not in doomed:
                    doomed.add(obj.id)
                    changed = True
        removed = [o for o in self.objects if o.id in doomed]
        self.objects = [o for o in self.objects if o.id not in doomed]
        self.dirty = bool(removed) or self.dirty
        return removed

    def duplicate(self, object_id: str) -> SceneObject | None:
        source = self.find(object_id)
        if not source:
            return None
        data = source.to_dict()
        data["id"] = str(uuid.uuid4())
        data["name"] = source.name + " Copy"
        data["parent_id"] = source.parent_id
        copy = SceneObject.from_dict(data)
        self.objects.append(copy)
        self.dirty = True
        return copy

    def validate(self):
        ids = [o.id for o in self.objects]
        if len(ids) != len(set(ids)):
            raise ValueError("Scene contains duplicate object IDs")
        known = set(ids)
        for obj in self.objects:
            if obj.parent_id and obj.parent_id not in known:
                raise ValueError(f"Missing parent for {obj.name}")
            _vec3(obj.position, (0, 0, 0))
            _vec3(obj.rotation, (0, 0, 0))
            _vec3(obj.scale, (1, 1, 1))

    def to_dict(self):
        self.validate()
        return {"format": SCENE_FORMAT, "version": SCENE_VERSION,
                "metadata": self.metadata, "world": {"objects": [o.to_dict() for o in self.objects]}}

    def save(self, filename: str | pathlib.Path | None = None):
        target = pathlib.Path(filename) if filename else self.path
        if target is None:
            raise ValueError("No scene path selected")
        target.parent.mkdir(parents=True, exist_ok=True)
        temp = target.with_suffix(target.suffix + ".tmp")
        self.metadata["name"] = target.stem
        payload = self.to_dict()
        if target.suffix.lower() == ".fx3scene":
            payload["format"] = LEGACY_SCENE_FORMAT
            payload["objects"] = payload.pop("world")["objects"]
        temp.write_text(json.dumps(payload, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        temp.replace(target)
        self.path = target
        self.metadata["name"] = target.stem
        self.dirty = False

    def load(self, filename: str | pathlib.Path):
        target = pathlib.Path(filename)
        payload = json.loads(target.read_text(encoding="utf-8"))
        scene_format = payload.get("format")
        if scene_format not in (SCENE_FORMAT, LEGACY_SCENE_FORMAT):
            raise ValueError("Not an XWE world scene or legacy FX3 scene")
        if scene_format == SCENE_FORMAT:
            world = payload.get("world")
            if not isinstance(world, dict):
                raise ValueError("XWEWorldScene is missing its world object")
            object_data = world.get("objects", [])
        else:
            object_data = payload.get("objects", [])
        if int(payload.get("version", 0)) != SCENE_VERSION:
            raise ValueError("Unsupported FX3 scene version")
        candidate = [SceneObject.from_dict(x) for x in object_data]
        old = self.objects
        self.objects = candidate
        try:
            self.validate()
        except Exception:
            self.objects = old
            raise
        self.metadata = dict(payload.get("metadata") or {"name": target.stem})
        self.path = target
        self.dirty = False


class Command:
    """Minimal undo/redo command interface."""
    label = "Command"
    def redo(self): raise NotImplementedError
    def undo(self): raise NotImplementedError


class CommandStack:
    def __init__(self, changed: Callable[[], None] | None = None):
        self._undo: list[Command] = []
        self._redo: list[Command] = []
        self.changed = changed or (lambda: None)

    def push(self, command: Command):
        command.redo()
        self._undo.append(command)
        self._redo.clear()
        self.changed()

    def undo(self):
        if not self._undo: return False
        command = self._undo.pop()
        command.undo()
        self._redo.append(command)
        self.changed()
        return True

    def redo(self):
        if not self._redo: return False
        command = self._redo.pop()
        command.redo()
        self._undo.append(command)
        self.changed()
        return True

    @property
    def can_undo(self): return bool(self._undo)
    @property
    def can_redo(self): return bool(self._redo)


class AddObjectCommand(Command):
    label = "Add Object"
    def __init__(self, scene: SceneDocument, obj: SceneObject):
        self.scene, self.obj = scene, obj
    def redo(self):
        if not self.scene.find(self.obj.id): self.scene.objects.append(self.obj)
        self.scene.dirty = True
    def undo(self):
        self.scene.remove(self.obj.id)


class DeleteObjectCommand(Command):
    label = "Delete Object"
    def __init__(self, scene: SceneDocument, object_id: str):
        self.scene, self.object_id = scene, object_id
        self.removed: list[SceneObject] = []
    def redo(self):
        self.removed = self.scene.remove(self.object_id)
    def undo(self):
        existing = {o.id for o in self.scene.objects}
        self.scene.objects.extend(o for o in self.removed if o.id not in existing)
        self.scene.dirty = True


class TransformCommand(Command):
    label = "Transform"
    def __init__(self, obj: SceneObject, attribute: str, before: list[float], after: list[float]):
        self.obj, self.attribute = obj, attribute
        self.before, self.after = list(before), list(after)
    def redo(self):
        setattr(self.obj, self.attribute, list(self.after))
    def undo(self):
        setattr(self.obj, self.attribute, list(self.before))


def scan_assets(root: str | pathlib.Path) -> list[pathlib.Path]:
    base = pathlib.Path(root)
    if not base.exists(): return []
    supported = {".obj", ".fbx", ".gltf", ".glb", ".dae", ".stl",
                 ".png", ".jpg", ".jpeg", ".bmp", ".tga", ".dds", ".tif", ".tiff",
                 ".wav", ".ogg", ".cs", ".hlsl", ".fx3scene", ".fx3mat", ".json"}
    return sorted(p for p in base.rglob("*") if p.is_file() and p.suffix.lower() in supported)

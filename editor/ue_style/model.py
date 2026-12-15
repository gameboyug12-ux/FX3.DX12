"""Scene data model, serialization, asset metadata and undoable commands."""
from __future__ import annotations

import json
import math
import pathlib
import uuid
import xml.etree.ElementTree as ET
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


def _write_value(parent: ET.Element, tag: str, value: Any):
    """Encode JSON-like values as typed XML nodes without losing nested properties."""
    node = ET.SubElement(parent, tag)
    if value is None:
        node.set("type", "null")
    elif isinstance(value, bool):
        node.set("type", "bool"); node.text = "true" if value else "false"
    elif isinstance(value, int):
        node.set("type", "int"); node.text = str(value)
    elif isinstance(value, float):
        node.set("type", "float"); node.text = repr(value)
    elif isinstance(value, str):
        node.set("type", "str"); node.text = value
    elif isinstance(value, dict):
        node.set("type", "map")
        for key, item in value.items():
            entry = _write_value(node, "Entry", item); entry.set("key", str(key))
    elif isinstance(value, (list, tuple)):
        node.set("type", "list")
        for item in value: _write_value(node, "Item", item)
    else:
        raise TypeError(f"Unsupported scene XML value: {type(value).__name__}")
    return node


def _read_value(node: ET.Element):
    kind, text = node.get("type", "map"), node.text or ""
    if kind == "null": return None
    if kind == "bool": return text.strip().lower() == "true"
    if kind == "int": return int(text)
    if kind == "float": return float(text)
    if kind == "str": return text
    if kind == "map": return {child.get("key", ""): _read_value(child) for child in node.findall("Entry")}
    if kind == "list": return [_read_value(child) for child in node.findall("Item")]
    raise ValueError(f"Unknown XML value type: {kind}")


class SceneDocument:
    def __init__(self):
        self.objects: list[SceneObject] = []
        self.path: pathlib.Path | None = None
        self.dirty = False
        self.metadata = {"name": "Untitled", "engine_version": "0.5.8_s"}
        self.building_catalog = []
        self.rt_precompute = {}
        self.rt_policy = {}
        self.platform_profiles = {
            "PC": {"mode": "path_tracing", "features": {"DXR": True, "PathTracing": True, "RTReflections": True, "RTShadows": True, "Denoiser": True, "Upscaling": "auto"}, "fallback": "hybrid_rt_baked_raster"},
            "XboxSeriesX": {"mode": "hybrid_rt_baked", "features": {"HardwareRT": "budgeted", "BakedGI": True, "Lightmaps": True, "ReflectionProbes": True, "DynamicRTReflections": "low_medium"}, "fallback": "baked_raster"},
            "XboxSeriesS": {"mode": "baked_raster", "features": {"BakedGI": True, "Lightmaps": True, "ReflectionProbes": True, "RasterPBR": True, "DynamicRT": False}, "fallback": "raster_pbr"},
        }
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
                "metadata": self.metadata,
                "world": {"objects": [o.to_dict() for o in self.objects]},
                "building_catalog": self.building_catalog,
                "rt_precompute": self.rt_precompute,
                "rt_policy": self.rt_policy,
                "platform_profiles": self.platform_profiles}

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
        else:
            root = ET.Element(SCENE_FORMAT, {"version": str(SCENE_VERSION),
                                             "engineVersion": str(self.metadata.get("engine_version", ""))})
            _write_value(root, "Metadata", self.metadata)
            _write_value(root, "BuildingLibrary", self.building_catalog)
            _write_value(root, "RTPrecompute", self.rt_precompute)
            _write_value(root, "RayTracingPolicy", self.rt_policy)
            _write_value(root, "PlatformProfiles", self.platform_profiles)
            world = ET.SubElement(root, "World")
            actors = ET.SubElement(world, "Actors")
            for obj in self.objects:
                actor = ET.SubElement(actors, "Actor", {
                    "id": obj.id, "name": obj.name, "type": obj.kind,
                    "parentId": obj.parent_id or "", "visible": str(obj.visible).lower(),
                    "locked": str(obj.locked).lower()})
                transform = ET.SubElement(actor, "Transform")
                for label, vector in (("Position", obj.position), ("Rotation", obj.rotation), ("Scale", obj.scale)):
                    ET.SubElement(transform, label, {"x": str(vector[0]), "y": str(vector[1]), "z": str(vector[2])})
                ET.SubElement(actor, "Mesh", {"src": obj.mesh})
                _write_value(actor, "Material", obj.material)
                components = ET.SubElement(actor, "Components")
                for component in obj.components:
                    node = ET.SubElement(components, "Component", {
                        "kind": component.kind, "enabled": str(component.enabled).lower()})
                    _write_value(node, "Properties", component.properties)
            ET.indent(root, space="  ")
            temp.write_bytes(ET.tostring(root, encoding="utf-8", xml_declaration=True))
        temp.replace(target)
        self.path = target
        self.metadata["name"] = target.stem
        self.dirty = False

    def load(self, filename: str | pathlib.Path):
        target = pathlib.Path(filename)
        raw = target.read_text(encoding="utf-8")
        if raw.lstrip().startswith("<"):
            root = ET.fromstring(raw)
            if root.tag != SCENE_FORMAT:
                raise ValueError("Not an XWEWorldScene XML document")
            if int(root.get("version", 0)) != SCENE_VERSION:
                raise ValueError("Unsupported XWEWorldScene version")
            metadata_node = root.find("Metadata")
            metadata = _read_value(metadata_node) if metadata_node is not None else {"name": target.stem}
            building_node = root.find("BuildingLibrary"); rt_node = root.find("RTPrecompute"); policy_node = root.find("RayTracingPolicy"); profiles_node = root.find("PlatformProfiles")
            loaded_buildings = _read_value(building_node) if building_node is not None else []
            loaded_rt = _read_value(rt_node) if rt_node is not None else {}
            loaded_policy = _read_value(policy_node) if policy_node is not None else {}
            loaded_profiles = _read_value(profiles_node) if profiles_node is not None else None
            world = root.find("World/Actors")
            if world is None:
                raise ValueError("XWEWorldScene is missing World/Actors")
            candidate = []
            for actor in world.findall("Actor"):
                transform = actor.find("Transform")
                def vector(label, default):
                    node = transform.find(label) if transform is not None else None
                    if node is None: return default
                    return [float(node.get(axis, default[i])) for i, axis in enumerate(("x", "y", "z"))]
                mesh_node = actor.find("Mesh")
                material_node = actor.find("Material")
                material = _read_value(material_node) if material_node is not None else {}
                components = []
                for node in actor.findall("Components/Component"):
                    props = node.find("Properties")
                    components.append(Component(node.get("kind", "Unknown"),
                                               node.get("enabled", "true").lower() == "true",
                                               _read_value(props) if props is not None else {}))
                candidate.append(SceneObject(
                    id=actor.get("id") or str(uuid.uuid4()), name=actor.get("name", "Actor"),
                    kind=actor.get("type", "StaticMesh"), parent_id=actor.get("parentId") or None,
                    visible=actor.get("visible", "true").lower() == "true",
                    locked=actor.get("locked", "false").lower() == "true",
                    position=vector("Position", [0, 0, 0]), rotation=vector("Rotation", [0, 0, 0]),
                    scale=vector("Scale", [1, 1, 1]), mesh=mesh_node.get("src", mesh_node.text or "") if mesh_node is not None else "",
                    material=material, components=components))
        else:
            payload = json.loads(raw)
            scene_format = payload.get("format")
            if scene_format not in (SCENE_FORMAT, LEGACY_SCENE_FORMAT):
                raise ValueError("Not an XWE world scene or legacy FX3 scene")
            if int(payload.get("version", 0)) != SCENE_VERSION:
                raise ValueError("Unsupported scene version")
            if scene_format == SCENE_FORMAT:
                world_data = payload.get("world")
                if not isinstance(world_data, dict):
                    raise ValueError("XWEWorldScene is missing its world object")
                object_data = world_data.get("objects", [])
            else:
                object_data = payload.get("objects", [])
            metadata = dict(payload.get("metadata") or {"name": target.stem})
            loaded_buildings = payload.get("building_catalog", [])
            loaded_rt = payload.get("rt_precompute", {})
            loaded_policy = payload.get("rt_policy", {})
            loaded_profiles = payload.get("platform_profiles")
            candidate = [SceneObject.from_dict(x) for x in object_data]
        old = self.objects
        self.objects = candidate
        try:
            self.validate()
        except Exception:
            self.objects = old
            raise
        self.metadata = dict(metadata or {"name": target.stem})
        self.building_catalog = loaded_buildings
        self.rt_precompute = loaded_rt
        self.rt_policy = loaded_policy
        if loaded_profiles is not None: self.platform_profiles = loaded_profiles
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
                 ".wav", ".ogg", ".cs", ".hlsl", ".fx3scene", ".xweworldscene", ".fx3mat", ".xwrtcache", ".xwlightmap", ".xwprobe", ".json"}
    return sorted(p for p in base.rglob("*") if p.is_file() and p.suffix.lower() in supported)

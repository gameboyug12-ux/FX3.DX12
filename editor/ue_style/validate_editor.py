"""Offline validation for the XWE Python editor package."""
from __future__ import annotations
import ast
import pathlib
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
PACKAGE = ROOT / "editor" / "ue_style"

def validate_sources() -> int:
    failures = []
    for path in sorted(PACKAGE.glob("*.py")):
        try:
            source = path.read_text(encoding="utf-8")
            compile(source, str(path), "exec")
            ast.parse(source, filename=str(path))
        except (SyntaxError, UnicodeError) as exc:
            failures.append(f"{path.relative_to(ROOT)}: {exc}")
    if failures:
        print("\n".join(failures), file=sys.stderr)
        return 1
    print(f"Python syntax OK: {len(list(PACKAGE.glob('*.py')))} files")
    return 0

def validate_scene_roundtrip() -> int:
    sys.path.insert(0, str(ROOT))
    from editor.ue_style.model import SceneDocument, SceneObject
    scene = SceneDocument()
    scene.objects.append(SceneObject(name="Validation Cube", kind="StaticMesh", mesh="builtin://cube"))
    with tempfile.TemporaryDirectory() as tmp:
        for suffix in (".xweworldscene", ".fx3scene"):
            path = pathlib.Path(tmp) / ("roundtrip" + suffix)
            scene.save(path)
            loaded = SceneDocument()
            loaded.load(path)
            loaded.validate()
            if len(loaded.objects) != len(scene.objects):
                raise AssertionError(f"Object count mismatch after {suffix} round-trip")
    print("Scene XML/legacy JSON round-trip OK")
    return 0

if __name__ == "__main__":
    raise SystemExit(validate_sources() or validate_scene_roundtrip())

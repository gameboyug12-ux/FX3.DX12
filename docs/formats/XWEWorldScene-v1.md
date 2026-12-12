# XWE World Scene (.xweworldscene)

Native serialized world document used by the XWE editor. It is UTF-8 JSON with a
versioned envelope; the extension distinguishes authored worlds from generic JSON
and imported mesh assets.

## Version 1

```json
{
  "format": "XWEWorldScene",
  "version": 1,
  "metadata": {
    "name": "Main",
    "engine_version": "0.5.7_s"
  },
  "world": {
    "objects": [
      {
        "id": "stable-uuid",
        "name": "Mesh Actor",
        "kind": "StaticMesh",
        "parent_id": null,
        "visible": true,
        "locked": false,
        "position": [0.0, 0.0, 0.0],
        "rotation": [0.0, 0.0, 0.0],
        "scale": [1.0, 1.0, 1.0],
        "mesh": "Assets/mesh.obj",
        "material": {
          "base_color": "#8aa4c8",
          "metallic": 0.0,
          "roughness": 0.55,
          "texture": ""
        },
        "components": []
      }
    ]
  }
}
```

- `format` must be `XWEWorldScene`; `version` currently must be 1.
- Object transforms are finite three-component vectors; IDs must be unique and
  parent references must resolve.
- Mesh/material paths are project-relative by convention; asset resolution is
  handled by the editor/runtime, not by this document parser.
- Save writes through a temporary file then replaces the target.
- The editor can still read legacy `.fx3scene` version-1 files (`FX3Scene`
  envelope with top-level `objects`). Saving with the legacy extension retains
  that envelope; saving as `.xweworldscene` writes the native format.
- This is a scene/world data format, not a binary mesh format. OBJ remains the
  interchange format for geometry.


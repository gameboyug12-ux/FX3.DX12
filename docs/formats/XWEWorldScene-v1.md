# XWE World Scene (.xweworldscene)

Native, versioned XML world document used by the XWE editor.

## Version 1

```xml
<?xml version="1.0" encoding="utf-8"?>
<XWEWorldScene version="1" engineVersion="0.5.7_s">
  <Metadata type="map">
    <Entry key="name" type="str">Main</Entry>
    <Entry key="engine_version" type="str">0.5.7_s</Entry>
  </Metadata>
  <World>
    <Actors>
      <Actor id="stable-uuid" name="Mesh Actor" type="StaticMesh"
             parentId="" visible="true" locked="false">
        <Transform>
          <Position x="0" y="0" z="0"/>
          <Rotation x="0" y="0" z="0"/>
          <Scale x="1" y="1" z="1"/>
        </Transform>
        <Mesh src="Assets/mesh.obj"/>
        <Material type="map">
          <Entry key="base_color" type="str">#8aa4c8</Entry>
          <Entry key="metallic" type="float">0.0</Entry>
          <Entry key="roughness" type="float">0.55</Entry>
          <Entry key="texture" type="str"/>
        </Material>
        <Components/>
      </Actor>
    </Actors>
  </World>
</XWEWorldScene>
```

- Root element must be `XWEWorldScene`; version 1 is currently supported.
- Metadata, material and component properties use typed XML values (`str`,
  `bool`, `int`, `float`, `null`, `map`, and `list`) to preserve nested data.
- Object transforms are finite three-component vectors; IDs must be unique and
  parent references must resolve.
- Mesh paths are project-relative by convention; asset resolution is handled by
  the editor/runtime.
- Save writes a temporary file and atomically replaces the destination.
- Legacy `.fx3scene` files remain JSON version 1 with the `FX3Scene` envelope.
  The loader also accepts previously written JSON `.xweworldscene` documents
  for migration; saving native scenes now emits XML.
- OBJ remains the geometry interchange format; this file stores world/scene data.

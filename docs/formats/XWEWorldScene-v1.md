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


## Building catalog and precomputed ray tracing

The native XML scene includes an extensible building catalog and an RT precompute manifest. These store metadata and references to bake outputs; they do not perform ray tracing or bake lighting themselves.

```xml
<BuildingLibrary>
  <Building type="map">
    <Entry key="id" type="str">residential_04</Entry>
    <Entry key="name" type="str">Residential Block 04</Entry>
    <Entry key="mesh" type="str">Assets/Buildings/residential_04.glb</Entry>
    <Entry key="category" type="str">residential</Entry>
    <Entry key="lods" type="list"><Item type="str">Assets/Buildings/residential_04_lod1.glb</Item><Item type="str">Assets/Buildings/residential_04_lod2.glb</Item></Entry>
    <Entry key="collision" type="str">Assets/Buildings/residential_04_collision.obj</Entry>
    <Entry key="metadata" type="map"><Entry key="floors" type="int">8</Entry><Entry key="material_variant" type="str">concrete_a</Entry></Entry>
  </Building>
</BuildingLibrary>
<RTPrecompute>
  <Settings type="map">
    <Entry key="enabled" type="bool">true</Entry>
    <Entry key="bake_version" type="int">1</Entry>
    <Entry key="mode" type="str">static_scene</Entry>
    <Entry key="scene_hash" type="str">sha256:...</Entry>
    <Entry key="artifacts" type="list">
      <Item type="map"><Entry key="kind" type="str">lightmap</Entry><Entry key="path" type="str">Baked/City.xwlightmap</Entry><Entry key="format" type="str">XWLM</Entry><Entry key="hash" type="str">sha256:...</Entry></Item>
      <Item type="map"><Entry key="kind" type="str">static_bvh</Entry><Entry key="path" type="str">Baked/City.xwrtcache</Entry><Entry key="format" type="str">XWBVH</Entry><Entry key="hash" type="str">sha256:...</Entry></Item>
      <Item type="map"><Entry key="kind" type="str">irradiance_probes</Entry><Entry key="path" type="str">Baked/City.xwprobe</Entry><Entry key="format" type="str">XWPR</Entry></Item>
    </Entry>
  </Settings>
</RTPrecompute>
```

Building records are typed maps so project-specific fields (footprints, floors, variants, collision, LODs, procedural parameters) can be added compatibly. The RT manifest can reference static BVH/BLAS acceleration caches, lightmaps, irradiance probes and denoiser guides. Format names are identifiers only: binary artifact readers and bake tools are not implemented by this serialization change. Runtime/editor consumers should validate scene and asset hashes, bake version and renderer compatibility, and rebuild stale artifacts.

The asset browser recognizes `.xwrtcache`, `.xwlightmap`, and `.xwprobe` as bake artifacts.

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


## Hybrid RT policy (dynamic + baked + raster lighting)

Scenes can declare per-actor RT routing. The policy is intentionally declarative; the renderer decides supported features and gracefully falls back when hardware, shader permutation or bake data is unavailable.

```xml
<RayTracingPolicy>
  <Policy type="map">
    <Entry key="dynamic" type="map">
      <Entry key="enabled" type="bool">true</Entry>
      <Entry key="actors" type="list"><Item type="str">hero_vehicle</Item><Item type="str">glass_shopfront_12</Item></Entry>
      <Entry key="features" type="list"><Item type="str">reflections</Item><Item type="str">contact_shadows</Item></Entry>
      <Entry key="quality" type="str">high</Entry>
    </Entry>
    <Entry key="static" type="map">
      <Entry key="enabled" type="bool">true</Entry>
      <Entry key="actors" type="list"><Item type="str">city_block_*</Item></Entry>
      <Entry key="features" type="list"><Item type="str">baked_indirect</Item><Item type="str">static_reflections</Item></Entry>
      <Entry key="cache" type="str">Baked/Downtown.xwrtcache</Entry>
    </Entry>
    <Entry key="lighting" type="map">
      <Entry key="mode" type="str">hybrid</Entry>
      <Entry key="dynamic_lights" type="bool">true</Entry>
      <Entry key="baked_gi" type="bool">true</Entry>
      <Entry key="fallback" type="str">raster</Entry>
    </Entry>
  </Policy>
</RayTracingPolicy>
```

Recommended routing: a small, explicitly selected set of hero objects, moving vehicles, selected glass/water and important dynamic shadow casters may use real-time DXR. Most static buildings/environment use baked indirect illumination, static reflection data and static acceleration structures. Ordinary objects use raster PBR with shadow maps/SSAO or probe-based lighting, without per-pixel RT. Actor lists may contain exact IDs or documented project glob patterns; glob expansion belongs to the scene resolver, not XML parsing. Avoid assigning an actor to mutually conflicting modes; dynamic RT takes precedence, then static bake, then raster fallback.


## Platform rendering profiles (PC / Xbox Series X / Xbox Series S)

A scene may carry per-platform rendering profiles while sharing one world/actor description. The profile is a target policy and must be intersected with runtime capability detection, feature level, memory budget and quality settings. Do not assume a console profile guarantees a feature is supported by the active build or SDK.

```xml
<PlatformProfiles>
  <Profile target="PC" mode="path_tracing" required="false">
    <Feature name="DXR" enabled="true" tier="hardware"/>
    <Feature name="PathTracing" enabled="true" quality="selectable"/>
    <Feature name="RTReflections" enabled="true"/>
    <Feature name="RTShadows" enabled="true"/>
    <Feature name="Denoiser" enabled="true"/>
    <Feature name="Upscaling" enabled="true" provider="auto"/>
    <Fallback mode="hybrid_rt_baked_raster"/>
  </Profile>
  <Profile target="XboxSeriesX" mode="hybrid_rt_baked" required="false">
    <Feature name="HardwareRT" enabled="true" quality="budgeted"/>
    <Feature name="BakedGI" enabled="true"/>
    <Feature name="Lightmaps" enabled="true"/>
    <Feature name="ReflectionProbes" enabled="true"/>
    <Feature name="DynamicRTReflections" enabled="true" quality="low_medium"/>
    <Fallback mode="baked_raster"/>
  </Profile>
  <Profile target="XboxSeriesS" mode="baked_raster" required="false">
    <Feature name="BakedGI" enabled="true"/>
    <Feature name="Lightmaps" enabled="true"/>
    <Feature name="ReflectionProbes" enabled="true"/>
    <Feature name="RasterPBR" enabled="true"/>
    <Feature name="DynamicRT" enabled="false"/>
    <Fallback mode="raster_pbr"/>
  </Profile>
</PlatformProfiles>
```

Profiles are descriptive XML metadata for the renderer configuration system. Actual Xbox support, GPU feature availability, SDK/GDK integration, memory and performance validation must be implemented and verified in the corresponding platform build. PC path tracing is optional and should fall back gracefully to hybrid RT or baked/raster modes.


## Runtime streaming extension (XWe 0.6.0)

The editor document remains game-agnostic. XWe's chunk streamer consumes an
optional `Streaming` section containing chunk coordinates and generic asset
references. This extension is intentionally independent of map dimensions and
gameplay rules; the game supplies its own world configuration and chooses which
chunk descriptors to emit.

```xml
<XWEWorldScene version="1" engineVersion="0.6.0" name="Example">
  <World>
    <Actors>
      <Actor id="station" name="Station" type="StaticMesh">
        <Transform>
          <Position x="120" y="0" z="80"/>
          <Rotation x="0" y="0" z="0"/>
          <Scale x="1" y="1" z="1"/>
        </Transform>
        <Mesh src="assets/models/station.obj"/>
      </Actor>
    </Actors>
  </World>
  <Streaming>
    <Chunk x="0" z="0">
      <Object id="station" kind="mesh" path="models/station.obj"
              required="true" x="120" y="0" z="80"/>
    </Chunk>
  </Streaming>
</XWEWorldScene>
```

The 0.6.0 runtime loader validates the root/version and chunk coordinate
syntax, then delegates asset resolution to the host callback. It does not yet
parse the complete editor actor/component graph, serialize scenes, or perform
OBJ-to-GPU upload itself. Asset paths are resolved against the caller-provided
asset root. Hosts must constrain that root to the project/package sandbox.
The `Streaming` chunk list may be a bootstrap subset; the game can provide
additional descriptors from its own world manifest.

Game-specific map dimensions, chunk size policy, biomes, mission zones and
spawn rules belong in the game project (for example, GameNull's
`world_config.json`), not in XWe's public engine headers.

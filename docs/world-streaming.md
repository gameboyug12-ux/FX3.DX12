# XWeWorldScene runtime chunk streaming

XML scene descriptor:
```xml
<WorldScene name="Forest" chunkSize="128" maxResidentChunks="48">
  <Chunk x="0" z="0" meta="chunks/0_0.meta.xml"/>
  <Chunk x="1" z="0" meta="chunks/1_0.meta.xml"/>
</WorldScene>
```

Chunk descriptor (`chunks/0_0.meta.xml`):
```xml
<Chunk>
  <Asset id="terrain_00" kind="terrain" meta="../terrain/terrain_00.meta.xml" required="true"/>
  <Asset id="house_01" kind="mesh" path="models/house_01.obj" required="false"/>
  <Asset id="forest_collision" kind="collision" path="collision/forest_00.bin"/>
</Chunk>
```

C++ use:
```cpp
#include "XWe/World/XWeWorldScene.hpp"
using namespace XWe::World;
bool ResolveAsset(const WorldAsset& asset, ChunkCoord coord, void* user) {
    // Connect to XWe MetaCatalog/resource system; schedule GPU upload on render thread.
    return true;
}
void ReleaseAsset(const WorldAsset& asset, ChunkCoord coord, void* user) {
    // Drop world references; let resource cache decide eviction.
}
XWeWorldScene scene;
WorldStreamConfig cfg;
cfg.asset_root = "Content";
cfg.worker_count = 3;
cfg.load_radius_chunks = 2.0f;
cfg.unload_radius_chunks = 3.0f;
cfg.max_resident_chunks = 48;
std::string error;
scene.LoadMeta("Content/world/forest.scene.xml", cfg, ResolveAsset, ReleaseAsset, nullptr, &error);
scene.UpdateStreaming(playerWorldX, playerWorldZ);
// Shutdown/destruction joins workers and releases resident asset references.
```

## Notes
- Scene and chunk XML are parsed once; per-chunk asset resolution runs asynchronously through WorldPartition workers.
- Resolver/release callbacks are integration seams for the existing `.meta` catalog and renderer. GPU resource operations should be marshalled to the render thread.
- World X/Z converts to chunk coordinates using `chunkSize`; load radius is rounded up to whole chunks and unload radius supplies hysteresis.
- `RequestChunk` and `ReleaseChunk` support explicit requests.
- Parser is intentionally dependency-free and accepts double-quoted attributes, inline `<Chunk>...</Chunk>` blocks, and `<Object>` / legacy `<Asset>` tags; it is not a general XML DOM parser.

# World chunk layout and streaming plan — 0.5.8_s

Target: fictional US-inspired state, 15,000–25,000 km², roughly 2,000 settlements.

## Spatial hierarchy

Use projected metric coordinates (local State Plane / suitable UTM zone), origin at world center, X east and Z north. Store CRS and source provenance in the world manifest; do not use raw longitude/latitude as meter coordinates.

| Layer | Cell size | Purpose | Residency |
|---|---:|---|---|
| World overview | 64 km | global overview, routing, weather | always |
| Macro region | 16 km | region metadata, biome, road graph summaries | CPU cache |
| Sector | 4 km | sector manifest, settlement/road/building indexes | CPU cache + nearby |
| Terrain chunk | 1 km × 1 km | heightfield, materials, terrain mesh/collision | streamed |
| Urban subchunk | 256 m × 256 m | dense buildings, props, street furniture | streamed in urban sectors |
| Interior | per building / room group | interiors and gameplay instances | on demand |

For 20,000 km², 1 km terrain cells produce about 20,000 terrain chunks (actual count depends on the state's shape and ocean/void mask). A 4 km sector grid is approximately 1,250 sectors by area. Use a polygon/coverage mask; do not allocate a full rectangular grid for excluded areas.

## Content per chunk

- terrain: height samples, normal/material layers, cliff/water masks.
- roads: clipped road segments with stable IDs; intersections shared through boundary IDs.
- hydrology: river/lake geometry and flow metadata.
- landcover: forest, scrub, agriculture, desert, urban masks.
- structures: building instances/footprints, procedural seed, archetype IDs.
- navigation: road graph fragments, pedestrian nav tiles, portals at chunk borders.
- gameplay: spawn points, POIs, missions, ownership/traffic metadata.
- manifest: version, bounds, dependencies, compressed sizes, hashes, CRS and licensing/provenance.

Use deterministic procedural generation keyed by (worldSeed, chunkX, chunkZ, layer, stableFeatureId), so unloading/reloading does not change placement.

## Runtime streaming rings (starting tuning values)

Distances are measured from player/camera focus; use hysteresis (load radius > unload radius).

- L0 visible/high detail: 0–1 km; full terrain, collision, nearby props and urban 256 m cells.
- L1 gameplay: 1–3 km; terrain + roads + building silhouettes; collision only where gameplay/AI needs it.
- L2 horizon: 3–8 km; simplified terrain/road meshes, impostors, no small props.
- L3 background: 8–24 km; coarse terrain/biome/major-road representation, optionally GPU clipmap.
- Beyond 24 km: world overview / sky / map representation, not individual chunk payloads.

Example hysteresis: load L1 at 3 km, unload only after 4 km; load L2 at 8 km, unload after 10 km. Tune with measured frame time and memory budgets, not fixed assumptions.

## Request priority

1. Visible chunks and missing dependencies (urgent).
2. Player movement direction / predicted route.
3. Collision and navigation ahead of player.
4. Nearby sectors and mission destinations.
5. Background horizon updates.

Priority score should combine distance, view-cone visibility, route relevance, predicted arrival time, estimated bytes and deadline. Prevent starvation by aging queued requests. Cancel or deprioritize stale prefetch when player direction changes.

## Threading and lifecycle

1. Main/game thread computes desired set and diffs it against current state.
2. Bounded worker pool performs file I/O, checksum, decompression and CPU decode.
3. Completed CPU payloads enter a bounded upload queue.
4. Render thread / graphics queue creates resources and uploads; track D3D12 fences.
5. Chunk becomes renderable only after required dependencies and upload fences complete.
6. Eviction removes gameplay references first, waits for GPU fences, then releases resources and returns pooled memory.

State model recommended: Unloaded -> QueuedIO -> Reading -> Decoding -> ReadyForUpload -> Uploading -> Resident; failures transition to Failed with retry/backoff. Unload path: Resident -> EvictPending -> Unloaded. A cancellation token/generation ID prevents an old asynchronous result from resurrecting a chunk after it was evicted or superseded.

## Budgeting and safeguards

- Separate budgets for disk queue, CPU decoded bytes, GPU resident bytes, collision, and urban instances.
- Reserve memory for player-near chunks; evict farthest/lowest utility first, never resources referenced by an in-flight GPU fence.
- Keep manifests/indexes small and independently addressable; avoid one monolithic state archive.
- Use compressed payloads and pooled aligned buffers. DirectStorage is an optional backend, not an assumed requirement; maintain overlapped-I/O fallback.
- Treat 7 GB/s as a target telemetry tier only. Schedule gracefully at measured device throughput; never stall gameplay waiting for a bandwidth target.
- Record load latency p50/p95/p99, bytes read, decompression time, upload time, queue depth, cache hit rate, resident bytes and hitch duration.

## 2,000 settlements

Store settlement metadata in the 4 km sector index and its geometry/asset references in the relevant terrain/urban chunks. Large cities span many chunks; do not force a settlement to fit one chunk. Small villages can be procedural archetype packages. Keep a global stable settlement ID and local chunk references.

## Existing implementation status

The branch currently has a neighborhood planner and a callback-based WorldPartition worker queue. This document defines the intended content hierarchy and end-to-end streaming lifecycle; it does not claim that the complete staged CPU decode, GPU upload/fence management, cancellation, LOD, or memory-budget pipeline is already implemented.

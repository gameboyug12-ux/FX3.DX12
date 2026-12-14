# 3,000 km² Open-World Streaming Profile — 0.5.8_s

Playable land area is 3,000 km² (coverage-mask area, not necessarily a rectangle), inspired by a fictional US state/region, with a catalog target of 2,000 settlements.

## Scale arithmetic
- Equivalent square: sqrt(3,000) = **54.77 km per side**.
- 250 m terrain chunks: **48,000 chunks by area** (16/km²); 55×55 km bounding grid is 48,400 before mask.
- 1 km sectors: approximately **3,000** by area; square bound 3,025.
- 11 km macro regions: approximately **25 region-equivalents**.
- Settlement density: **0.667/km²**, unusually high if every entry is a standalone town. Treat the catalog broadly (districts, hamlets, suburbs, unincorporated communities) and reserve bespoke simulation for a smaller subset.

## Hierarchy
| Layer | Size | Payload |
|---|---:|---|
| Macro region | 11 km | biome/weather, road summaries, settlement catalog |
| Sector | 1 km | indexes, clipped roads, hydrology, land-use/building ranges |
| Terrain chunk | 250 m | heightfield, material masks, collision tile |
| Urban subchunk | 125 m | buildings, props, traffic/nav detail |
| Interior | on demand | rooms and mission/gameplay instances |

Use suitable projected metric coordinates, coverage masks, stable feature IDs, deterministic generation seeds, boundary IDs, and provenance/licensing metadata.

## LOD starting distances
- L0: 0–300 m full local detail.
- L1: 300 m–1 km mid-detail and selected collision.
- L2: 1–3 km simplified terrain/buildings and road graph.
- L3: 3–8 km coarse terrain and silhouettes/impostors.
- L4: 8–20 km horizon; beyond use overview/sky/map representation.

Tune using measured frame-time and memory budgets; use load/unload hysteresis to prevent thrashing.

## Scope caveat
WorldScaleProfile.hpp adds sizing arithmetic and distance-to-LOD policy only. WorldPartition remains a bounded callback worker coordinator; this is not a claim of complete streaming. Production still requires cancellation/generation IDs, CPU decode and upload queues, D3D12 fence-aware residency, budgeted eviction, telemetry and platform IO integration.

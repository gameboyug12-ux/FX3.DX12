# World-scale alpha target — 15,000 km²

**Target:** a traversable game world whose authored/playable extent is at least 15,000 km².
**Status:** engineering target, not a currently measured capability or release guarantee.

## Interpretation

The area is world coverage, not simultaneously resident or rendered geometry. Runtime memory
must scale primarily with the active streaming window, content complexity and configured
budgets—not with the total authored world area.

A square equivalent is approximately 122.5 km on each side; real maps may be irregular.

## Required alpha capabilities

- Stable world-coordinate and chunk-coordinate mapping, including negative coordinates.
- Deterministic chunk lifecycle and bounded request queues.
- Async disk read and CPU decode; renderer-thread/queue-owned GPU resource creation and upload.
- Priority streaming by camera distance, visibility and gameplay relevance.
- Cancellation/coalescing of stale requests when the camera moves quickly.
- Explicit resident CPU/GPU memory budgets, back-pressure and eviction policy.
- Terrain/mesh LOD, HLOD, frustum culling and occlusion culling.
- Seam-safe neighboring chunk borders, terrain stitching and stable material/texture residency.
- Save/restore and failure recovery for streamed gameplay state.
- Teleport/fast-travel stress tests and missing/slow asset fallback.
- Instrumentation: queue depth, load/decode/upload latency, resident chunks, CPU bytes, GPU bytes,
  eviction counts, dropped requests and frame-time percentiles.

## Proposed test gates (must be measured on declared reference hardware)

1. Synthetic and representative content coverage for at least 15,000 km².
2. Repeated traversal across chunk boundaries with no persistent state leaks.
3. Sustained fast traversal and teleport tests without unbounded queues or memory growth.
4. No visible holes/popping beyond explicitly documented LOD transition behavior.
5. Streaming stalls and unavailable assets degrade gracefully; no crash or deadlock.
6. Publish P50/P95/P99 frame time and streaming latency, plus peak committed/resident RAM and VRAM.
7. Test cold-cache and warm-cache runs separately; include GPU debug-layer validation.

## Current implementation note

The current `WorldPartition` is a lifecycle coordinator, not a complete world streamer:
callbacks still own actual IO, serialization, prioritization, GPU uploads and eviction. This branch
has bounded pending work, duplicate request rejection, unload-state cleanup and lifecycle smoke
coverage wired into Windows CI. It does **not** yet demonstrate a 15,000 km² integrated world,
terrain system, asset residency manager, HLOD, or performance qualification.

## Alpha acceptance

Do not label the 15,000 km² scale goal achieved until the reference-world test is integrated,
automated where practical, run on reference hardware, and its logs/metrics are attached to a
release candidate.

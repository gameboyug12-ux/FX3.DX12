# XWe 0.5.6 — Large World / Arc B580 target

Design target (not a measured guarantee):
- Extent: 100 km x 150 km = 15,000 km².
- Logical partition: 1 km cells, 100 x 150 = 15,000 cells.
- Origin-rebase threshold 10 km; snap 1 km.
- Arc B580 target: 12 GB class, 1440p output, FSR3 Quality, RT Medium,
  native frame-time goal 33.3 ms (30 FPS), optional generated presentation goal near 60.
- Application accounting budget configured at 10.5 GiB; not a guarantee of OS/driver allocation.

## Implemented in this branch
- Config data headers: LargeWorldConfig, ArcB580_1440pHigh, VisibilityConfig.
- WorldOrigin: double-precision absolute position and camera-triggered snapped rebasing.
- WorldPartition: worker-thread request queue and chunk lifecycle callbacks.
- DX12HZBBuilder: creates a mipmapped R32_FLOAT pyramid and dispatches a conservative
  max-depth reduction (normal Z) / min-depth reduction (reverse Z) compute shader.
- ResidencyBudget: CPU-side resource byte accounting, priority/LRU eviction callbacks.
- Optional WorldPartition lifecycle smoke test target.
- HZB compute shader is compiled into the DXC shader target.

## Still requires integration/validation
- WorldPartition callbacks are supplied by game/asset system: serialization, actual async
  asset IO, GPU upload scheduling, chunk dependency graph, and persistence are not built-in.
- HZBBuilder produces the depth pyramid. Per-object projected-bounds occlusion tests,
  indirect argument compaction, renderer integration, temporal hysteresis, and false-positive
  validation still need to be wired into a scene renderer.
- ResidencyBudget is a policy/accounting layer. It does not itself call D3D12 residency
  APIs, create tiled resources, or manage virtual-texture page tables.
- FSR3Loader validates and loads the required DLL exports. The repo currently lacks AMD
  FidelityFX FSR3 SDK headers/runtime ABI integration and resource/motion-vector dispatch
  wiring, so it is not an executable FSR3 upscaler/Frame Generation implementation.
  The SDK/runtime must be supplied and integrated before advertising FSR3/FG as working.
- RT Medium needs scene-dependent quality knobs and GPU profiling.
- 30 native / ~60 generated FPS is an engineering target, not a B580 benchmark result.

Build/test:
- Configure with DXC available and XWE_BUILD_DX12_BACKEND=ON for the DX12 engine.
- Set XWE_BUILD_WORLD_TESTS=ON to build the partition smoke test.
- Run on Windows with MSVC/Windows SDK; no CI/build result is asserted by this change.

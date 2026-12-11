# XWe 0.5.6 — Large World / Arc B580 performance target

This branch adds public configuration headers for the proposed game target:

- World extent: 100,000 m × 150,000 m (15,000 km²).
- 1 km partition cells: 100 × 150 = 15,000 logical cells.
- Origin-rebase threshold: 10 km from local origin (configurable).
- Streaming radius: 3 chunks; prefetch radius: 5 chunks (configurable).
- Arc B580 profile: 1440p output, FSR 3 Quality target, RT Medium, HZB occlusion,
  mesh/HLOD and instancing enabled, 30 FPS native frame-time target (33.33 ms).
- Frame Generation goal: optional, target ~60 displayed FPS from stable ~30 FPS base;
  generated and native FPS must be reported separately.
- Application-managed VRAM budget target: 10.5 GiB of 12 GiB capacity.

Headers:
- `XWe/World/LargeWorldConfig.hpp`
- `XWe/Rendering/Profiles/ArcB580_1440pHigh.hpp`
- `XWe/Rendering/VisibilityConfig.hpp`

## Important implementation status

These are engine-facing configuration/data contracts, not a claim that the full
runtime systems are already implemented. This commit does not add an HZB compute
pass, world-partition asset streamer, FSR SDK integration, AMD Frame Generation
runtime, virtual-texture residency manager, or Arc B580 benchmark. The existing
FSR3 loader remains optional and requires the corresponding runtime/SDK setup.
Performance targets must be validated with profiling in representative scenes.

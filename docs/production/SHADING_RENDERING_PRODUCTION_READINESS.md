# FX3.DX12 Shading & Rendering Production Readiness

Branch: `release/0.5.7_s`
Status: **Not production-ready / audit and acceptance plan**. This document does not claim GPU validation.

## Production acceptance rule

A rendering feature is production-ready only when it has:
1. Defined CPU/GPU ABI and descriptor/root-signature contract (including register spaces, formats, strides, alignment and lifetime).
2. Validated shader compilation for every entry point/profile with DXC and warning policy.
3. GPU resource-state and queue synchronization correctness, fence-based retirement and device-loss handling.
4. Deterministic fallback path when a capability is absent.
5. Automated tests plus real Windows DX12/DXR runtime validation and image-based regression captures.
6. Performance budgets and telemetry on representative low/mid/high hardware.
7. User-facing configuration, diagnostics and documented limitations.

## Target frame graph

1. **Frame setup** — camera matrices, jitter, exposure, frame constants; validate finite values.
2. **Visibility** — frustum + GPU occlusion/HZB; indirect draw generation and bounded buffers.
3. **Depth prepass** — reversed-Z policy explicitly selected, depth clear/compare and projection conventions tested.
4. **Opaque raster** — material/vertex ABI, alpha-mask handling, normal/tangent transforms, velocity output.
5. **G-buffer** — documented formats, linear color, world/view normal convention, material flags, depth.
6. **Lighting** — clustered/tiled light lists, physically based BRDF (GGX/Smith/Schlick), energy conservation, IBL.
7. **Shadows** — cascaded shadow maps fallback; optional DXR inline/dispatch shadows behind capability and quality settings.
8. **Reflections/GI** — SSR/roughness-aware fallback; DXR hybrid/path tracing only when supported, bounded rays and temporal accumulation.
9. **Temporal** — motion vectors, history reprojection, disocclusion rejection, neighborhood clamping and reset conditions.
10. **Post** — exposure/tone mapping in linear HDR, bloom optional, upscale/AA, output transfer (sRGB/HDR10).
11. **Present** — swapchain color-space validation, tearing policy, frame pacing and fence retirement.

## Current audited blockers

- The existing DX12 renderer integration is explicitly documented as clear/draw scaffolding: no complete root-signature/PSO/material/descriptor/render-graph/texture pipeline.
- DXR state object/SBT/dispatch hookup exists as a partial route, but raster G-buffer producer, scene resource population, TLAS lifecycle, descriptor validation and output composition remain caller responsibilities.
- Hybrid deferred shader declares t0–t15/u0, while implementation documentation describes a 12-SRV layout and says active t0–t11 with reserved t12–t15. This contract must be reconciled and versioned before shipping.
- Hybrid deferred's RT hit path uses a fixed geometry-slot assumption (16 geometries per instance), structured buffers and CPU-populated table; instance/geometry indexing and bounds must be validated against actual BLAS build inputs.
- The hybrid deferred raygen currently performs direct lighting plus stochastic reflection and GI rays but does not implement a complete unbiased, temporally accumulated PBR path tracer; material texture arrays are declared but not sampled in hit shading.
- The hybrid path tracer hardcodes camera origin/direction, light, samples and bounce count; it is a preview/prototype, not an integrated scene-camera production path.
- Current FXAA spatial upscaler is not FSR/DLSS and must be labeled as spatial fallback, not temporal reconstruction.
- RTcolor uses inline RayQuery and resource conventions separate from the deferred shader; register layout and output semantics need a unified ABI.
- PhysicsIntegrate is a prototype and is not part of renderer acceptance; it should not be represented as a production shading feature.
- Previous repository audit states no Windows SDK/D3D12 runtime was available in that environment; local source edits alone cannot verify shaders or GPU behavior.

## Required implementation phases

### P0 — contracts and build gates
- Create versioned shader ABI headers and matching C++ structs with static size/offset assertions.
- Define root-signature layouts per pass, descriptor heap ownership, binding validation and shader reflection checks.
- Add DXC compile matrix for VS/PS/CS/lib profiles and fail CI on errors; track warnings.
- Add resource-state graph validation and fence-based upload/deferred-release queues.

### P1 — stable raster baseline
- Finish forward/deferred PSOs, depth, G-buffer, material/texture upload, sampler policy and draw submission.
- Implement robust PBR direct lighting, IBL, cascaded shadows and exposure/tone mapping.
- Add GPU timestamps, debug views, validation-layer/debug-layer CI and golden-image tests.

### P2 — temporal & scalable
- Motion vectors and temporal AA/upscaler integration; explicit FSR SDK integration where licensed/available.
- HZB/occlusion, clustered lighting, indirect draws, streaming residency budgets.
- Dynamic resolution and per-feature quality fallback.

### P3 — optional DXR
- Capability checks (DXR tier, shader model, formats), BLAS/TLAS lifetime/update/refit, SBT validation.
- Inline ray-query shadows/reflections as optional quality path; raster fallback always available.
- Temporal denoising, ray budgets, disocclusion and stability validation; no unsupported hardware assumptions.

### P4 — release qualification
- Test matrix: WARP (functional only), at least two DX12 GPUs/vendors, DXR-capable and non-DXR systems.
- Scenes: empty, high draw-call, dense geometry, alpha-tested foliage, large coordinates, streaming/unload, resize/minimize, device removal.
- Performance captures at 1080p/1440p/4K; VRAM and transient memory peak; frame pacing; long soak.
- Ship signed binaries, reproducible build instructions, known-issues list and crash diagnostics.

## Do not claim until verified

No “production-ready”, “DXR stable”, “FSR integrated”, “console-ready”, or target FPS claims without build artifacts, GPU validation and reproducible tests. Xbox/PlayStation require platform SDK access, platform-specific backend work and certification; a desktop DX12 codebase alone does not provide console support.

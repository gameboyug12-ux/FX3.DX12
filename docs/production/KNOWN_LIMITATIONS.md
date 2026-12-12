# Known limitations and release caveats

This page consolidates documented scope boundaries; it is not an exhaustive bug tracker. Re-check current code and issue tracker before each release.

## Renderer/editor

- The branch README states that scene actors/transforms are persisted but are not converted into GPU mesh instances in the DXR viewport.
- Transform edits do not rebuild BLAS/TLAS in the described editor workflow.
- Mesh import, camera controls, dynamic scene rendering, materials, multi-bounce path tracing, accumulation, denoising and FSR are identified as future work in the README's editor/DXR context.
- The engine DLL's application lifecycle path and editor preview are distinct; the documented PySide6 viewport is a scene-document preview, not an embedded engine viewport.

## Assets

- XWTX v1 is documented as a fixed 32-byte little-endian header plus RGBA8 payload. Consumers must validate exact layout and payload bounds.
- A converter is not equivalent to a runtime loader. Do not advertise BC7/XWTX v2 runtime support until loader, mip parsing, upload and validation are integrated and tested.
- Spatial FXAA integration is documented; visual quality and performance qualification remain release evidence requirements.

## DXR and shader model

- DXR support is hardware/driver dependent and must be capability-gated.
- The hybrid deferred DXR shader uses `GeometryIndex()` in closest-hit; its CMake compilation profile has been upgraded from `lib_6_3` to `lib_6_5` to address the reported intrinsic/profile mismatch. DXC compilation and runtime feature-tier gating are still unverified; keep this release caveat until a Windows shader build and validation pass.
- The existence of a DXR validation triangle or facade does not establish a production path tracer.

## Animation / character simulation

Any Euphoria-style controller, active-ragdoll or biomechanics implementation described in project documentation is prototype-level unless a complete contact/constraint solver, terrain-aware recovery, deterministic/stability testing and target performance are demonstrated. Do not market it as a full proprietary Euphoria equivalent.

## Qualification

These caveats should be removed only when the underlying limitation is actually fixed and tests/evidence are linked—not merely when documentation is edited.

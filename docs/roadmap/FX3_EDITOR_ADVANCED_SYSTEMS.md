# FX3 Editor Advanced Runtime Systems Roadmap

Target branch: `release/0.4.5`

This document defines the implementation sequence for Blueprint visual scripting, PBR materials and textures, GPU rigid-body physics, and AMD FidelityFX Super Resolution Frame Generation (FSR FG).

## Current baseline (verified from this branch)

- The PySide6 editor is a dockable scene editor and Qt-painted viewport preview. It is not yet embedded in the native D3D12 renderer.
- `MaterialLab` edits a small set of material metadata fields and displays a color swatch. It does not compile a material graph or preview a GPU shader.
- `PhysicsWorkbench` previously edited project metadata only. The first settings increment now exposes GPU D3D12 as the target backend, CPU fallback, fixed step, substeps, gravity, sleeping and a target body count; these settings are persisted in the `.fx3proj` descriptor. This is configuration only: no GPU rigid-body solver is implemented by this change.
- The existing `FSR3Loader` loads legacy individual FSR 3 DLL names and validates exports. The engine currently logs that GPU dispatch is not enabled. This loader is not a completed integration of the current AMD FSR SDK/API.
- The renderer currently has a basic D3D12 swapchain, a depth buffer, a small raster scene and a spatial upscale pass. Motion-vector, reactive-mask, transparency/composition, frame-pacing and frame-generation dispatch integration are not complete.
- There is no Blueprint graph runtime or graph compiler in the current editor/engine.

## Target architecture

### 1. AMD FSR Frame Generation

Use the AMD FSR SDK through its signed API loader and official SDK headers. Keep AMD-specific code behind an engine-owned interface so the editor and gameplay runtime do not depend on AMD types.

Planned runtime modules:
- `xwe_framegen.dll`: backend-neutral frame-generation lifecycle, capability reporting, configuration and diagnostics.
- DX12 implementation inside the existing renderer initially; split to a dedicated backend only after the interface stabilizes.
- AMD adapter: SDK loader, effect creation/destruction, dispatch, swapchain integration and version/capability selection.

Required renderer inputs and integration work:
- Consecutive rendered color frames.
- Render-resolution motion vectors with documented scale/jitter conventions.
- Depth buffer with documented depth convention.
- Frame time, camera transforms/jitter, reset flags and resource state tracking.
- Reactive/transparency composition inputs where required by the selected SDK path.
- Correct queue synchronization, resource barriers, generated-frame presentation and pacing.
- Resize, device-loss, HDR, windowed/fullscreen and enable/disable lifecycle handling.

Do not label FSR FG as active until a real SDK dispatch and presentation path runs on supported hardware. If the SDK or hardware is unavailable, report a clear capability reason and keep normal presentation working.

AMD SDK compatibility note: AMD FSR SDK 2.4 documents FSR Frame Generation 4.0.2 and Frame Generation Swapchain 4.0.0 for supported RX 9000-series hardware, with FSR 3.1.6 / Swapchain 3.1.7 compatibility paths on other supported hardware. The SDK requires its signed API loader DLLs and corresponding effect DLLs; use the current official SDK package rather than assuming the old `ffx_fsr3_x64.dll` export layout.

### 2. GPU rigid-body physics

Keep the physics API independent from D3D12 types. Initial GPU implementation target is D3D12 compute.

Planned runtime modules (create only when they contain real implementation):
- `xwe_physics.dll`: public physics API, world/body/shape handles, settings and CPU fallback contract.
- GPU compute implementation: broadphase candidate generation, narrowphase/contact generation, constraint solving, integration, sleep/wake and GPU readback/debug paths.
- Renderer interop: explicit resource ownership and fences; physics must not assume the graphics queue can consume compute outputs without synchronization.

Milestones:
1. Define stable body/shape descriptors, collision layers, material properties, fixed-step accumulator and deterministic CPU reference tests.
2. Implement GPU integration and broadphase for supported primitive colliders (sphere, box and capsule), with capacity checks and overflow diagnostics.
3. Add contact generation and iterative constraint solver; implement stacking, friction, restitution, joints and sleeping.
4. Add mesh collision cooking and static/kinematic bodies.
5. Add GPU debug draw/readback, profiling and stress tests.
6. Add CPU fallback with equivalent serialized settings and clear feature parity reporting.

The first GPU milestone must be limited and measurable; do not call it a full rigid-body engine until contact solving, stability, collisions, constraints and lifecycle tests pass.

### 3. PBR Material and Texture Editor

- Replace the current swatch-only Material Lab with a node graph model and a separate preview viewport.
- Define a versioned material asset format with Base Color, Metallic, Roughness, Normal, AO, Emissive and texture-coordinate inputs.
- Add texture import metadata: color space, normal-map interpretation, compression, mip generation, dimensions and format.
- Compile graph assets into HLSL through a deterministic material compiler and cache by graph hash.
- Validate graph cycles, pin types, missing assets and unsupported nodes before shader compilation.
- Connect material assets to the renderer's real descriptor/resource binding path before advertising live preview.

### 4. Blueprint visual scripting

- Define a versioned graph asset schema: nodes, typed pins, links, variables, functions and event entry points.
- Add graph editing UI with zoom/pan, searchable node palette, typed connection validation, undo/redo and graph diagnostics.
- Start with a small executable subset: BeginPlay, Tick, input events, Branch, comparison, arithmetic, variable get/set, transform operations and print/log.
- Compile validated graphs to a documented intermediate representation, then execute through the C++ runtime.
- Add breakpoints, execution tracing and variable inspection only after deterministic graph execution exists.
- Keep C# editing in the separate Electron application; do not embed a source-code editor into the PySide6 scene editor.

## Implementation order and acceptance gates

| Phase | Deliverable | Acceptance gate |
|---|---|---|
| A | Project settings schema and editor controls | Settings survive close/reopen of a real `.fx3proj` |
| B | GPU physics API + CPU reference | Unit tests for transforms, fixed-step and primitive collision cases |
| C | D3D12 GPU physics compute | GPU results validated against reference; no unbounded buffers or queue hazards |
| D | Material graph + texture assets | Graph validates, compiles HLSL and produces a real renderer preview |
| E | Blueprint graph editor/runtime | Saved graph reloads, compiles and executes test graphs deterministically |
| F | AMD FSR FG SDK integration | Real generated frames presented on supported hardware; clean fallback otherwise |

No placeholder DLLs are allowed. Add a CMake target only when source code implements the advertised module. Do not claim a Windows/MSVC build or GPU test passed unless it was actually run.

## First increment delivered with this roadmap

- Added project settings for GPU D3D12 physics, CPU fallback, fixed update, solver substeps, sleep, target body count and AMD FSR Frame Generation.
- Added editor controls to select those settings.
- Opening a project folder now initializes its project settings context; saving settings writes the `.fx3proj` descriptor.
- Runtime status remains explicitly marked as not yet implemented.

# FX3 0.5.1 — Game Starter / Custom GPU Physics

This branch now has an opt-in Win32 starter executable that runs the engine's frame callbacks and dispatches the in-repository custom DX12 compute physics prototype. It does not integrate PhysX or Jolt.

## Build (Windows x64, Visual Studio 2022)

Install the Windows 10/11 SDK, Visual Studio C++ workload, CMake 3.24+, and DXC. Configure from a Visual Studio Developer PowerShell:

```powershell
cmake -S . -B build -DDXC_EXECUTABLE="C:/Tools/dxc/bin/dxc.exe" -DXWE_BUILD_PHYSICS_SANDBOX=ON -DXWE_BUILD_PHYSICS_TESTS=ON -DXWE_BUILD_GAMEPLAY_TESTS=ON
cmake --build build --config Debug --target xwe_physics_sandbox
ctest --test-dir build -C Debug --output-on-failure
```

The sandbox executable and engine shaders are emitted into the build's `engine/` output directory. Launch `build/engine/xwe_physics_sandbox.exe` (configuration may vary by generator).

## Engine callbacks

`EngineConfig.callbacks` provides:

- `on_initialize(ID3D12Device*)`: create gameplay systems and initialize the custom backend with the engine's device.
- `on_update(float deltaSeconds, const GameplayInputFrame&)`: game update before renderer submission.
- `on_shutdown()`: release owned systems before renderer/device teardown.

Default sample input mapping is WASD, Space, Shift, Ctrl, E, left mouse, right mouse. Applications can replace this input layer with their own bindings.

## Engine-facing PhysicsWorld API\n\nThe public facade is `XWe::Physics::DX12PhysicsWorld`, implementing the existing `IPhysicsWorld` interface. It provides object create/destroy/state access, fixed-step forwarding and a bounding-volume raycast query. Raycast currently uses bounding spheres for Box/Capsule and a horizontal plane query; it is not exact mesh/shape ray tracing.\n\n## Physics prototype usage

```cpp
XWe::Physics::PhysicsObjectRegistry bodies;
XWe::Physics::DX12ComputePhysicsBackend gpuPhysics;
HRESULT hr = gpuPhysics.Initialize(device, shaderPath);
auto bodyId = bodies.Create(desc);
hr = gpuPhysics.Step(bodies, 1.0f / 60.0f);
const auto* state = bodies.GetState(bodyId);
```

The starter demonstrates a static horizontal plane and eight sphere bodies, a fixed-step accumulator, GPU dispatch, and state readback. The compute backend currently blocks on a fence/readback each Step so it is easy to inspect and reason about; it is not yet a high-throughput asynchronous production solver.

## Current implementation boundary — read before building a game on it

Implemented in this slice:

- DX12 compute queue, root signature, compute PSO, SRV/UAV descriptor table, upload/default/readback resources, transitions, UAV barrier and fence.
- HLSL integration/gravity and prototype sphere-vs-sphere contacts using bounding radii.
- Static horizontal plane collision (world +Y normal), approximate restitution/friction and positional correction.
- Generational PhysicsObject IDs and entity association data type.
- Engine frame callbacks and a minimal Win32 action sampler.

Not yet production-complete:

- The collision loop is O(N²), with all active slots tested; use only small prototype scenes until a spatial-grid or sweep-and-prune broadphase is implemented.
- Box and capsule are currently reduced to bounding spheres for contacts; no exact shape manifolds.
- Plane is horizontal +Y only; no oriented plane.
- Collision layer/mask filtering is stored in descriptors but not yet applied by the GPU kernel.
- No angular rigid-body integration, joints, CCD, sleeping, ragdoll, or robust stacked-contact solver.
- Per-step full snapshot upload and blocking GPU readback create synchronization overhead.
- Physics objects are not yet consumed by the engine's renderer; the sandbox validates simulation/API plumbing, not visible mesh rendering.
- No Windows build or hardware runtime validation has been executed by this authoring session.

Treat this as the first playable-engine foundation branch, not a production physics release. The next required milestone is scalable broadphase + collision filtering + asynchronous double/triple-buffered readback, then renderer-facing transforms and a controllable character capsule.

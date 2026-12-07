# FX3 0.5.1 — Custom DX12 Compute Physics

## Goal

Define the 0.5.1 scope as an engine-owned physics backend implemented with DirectX 12 compute shaders and HLSL. No PhysX, Jolt, or other third-party physics runtime. CPU owns authoring, lifecycle, gameplay-facing APIs, and orchestration; GPU performs the targeted simulation pipeline. This is a roadmap/specification, not a claim that the implementation already exists.

## Design principles

- Keep physics independent from rendering and DXR. DXR acceleration structures are not the physics collision backend.
- Use stable generational IDs; never expose raw GPU buffer indices as public object identity.
- Keep simulation state GPU-resident where practical; provide explicit, selective readback for gameplay consumers.
- Use a fixed simulation timestep with accumulator and bounded catch-up steps.
- Define capability/fallback behavior and report unsupported shapes/features explicitly.
- Avoid promising cross-vendor bitwise determinism.

## Public API (target)

```cpp
struct PhysicsObjectID { uint32_t index; uint32_t generation; };
struct PhysicsObjectDesc {
    Transform transform;
    PhysicsShapeDesc shape;
    float mass;
    float friction;
    float restitution;
    uint32_t collisionLayer;
    uint32_t flags;
};

class PhysicsWorld {
public:
    PhysicsObjectID CreateObject(const PhysicsObjectDesc&);
    bool DestroyObject(PhysicsObjectID);
    bool SetTransform(PhysicsObjectID, const Transform&);
    bool SetVelocity(PhysicsObjectID, Vec3 linear, Vec3 angular);
    bool ApplyForce(PhysicsObjectID, Vec3 force);
    bool ApplyImpulse(PhysicsObjectID, Vec3 impulse);
    void Step(float fixedDeltaTime);
    bool RequestStateReadback(PhysicsObjectID);
    bool TryGetState(PhysicsObjectID, PhysicsState&) const;
};
```

API signatures are illustrative; align naming and math types with existing XWe conventions during implementation.

## Object model

- `PhysicsObjectID`: index + generation handle, validated on every API access.
- `PhysicsObjectDesc`: creation-time shape/material/mass/layer flags.
- `PhysicsObjectLink`: mapping between gameplay EntityID and PhysicsObjectID; lifecycle policy must be explicit (destroy entity, body, or detach independently).
- `PhysicsShapeDesc`: initial supported primitives Box, Sphere, Capsule, Plane; shape data stored separately from dynamic state.
- `PhysicsMaterial`: friction and restitution; define combine rules (e.g. documented average/max) and test them.
- Static, dynamic, and kinematic body flags; kinematic motion must be prescribed rather than solver-integrated.

## GPU data layout

Create explicit aligned CPU mirrors for structured buffers and validate sizes/offsets. Initial SoA or tightly packed structured-buffer layout should be benchmarked; do not prematurely expose layout as public ABI.

Required logical buffers:

- BodyState: position, orientation, linear/angular velocity
- BodyProperties: inverse mass, material values, flags, layer/mask
- ShapeData: primitive type and dimensions
- BroadphaseBounds: AABB per active body
- PairBuffer + pair count/capacity/overflow flag
- ContactBuffer + contact count/capacity/overflow flag
- Solver scratch/constraint data
- GPU counters and diagnostic flags
- Optional indirect dispatch arguments only after correctness is established

Every append/counter buffer needs explicit capacity, overflow detection, and safe behavior. Silent buffer overflow is a release blocker.

## Compute pipeline

1. Apply queued CPU commands and upload changed authoring data.
2. Integrate forces/velocities for dynamic bodies.
3. Update world bounds.
4. Broadphase candidate generation (initial implementation may use a simple GPU grid or sweep strategy; choose based on measured workload and document limits).
5. Pair filtering: self-pairs, static-static, collision layers/masks, invalid/stale IDs.
6. Narrowphase for supported primitive pairs.
7. Contact generation and bounded contact storage.
8. Iterative contact/constraint solver (initially sequential impulse/Jacobi-style GPU-compatible formulation; specify convergence and iteration controls).
9. Position correction and state finalization.
10. Publish GPU completion/fence state; selective asynchronous readback.

Do not claim arbitrary convex meshes, continuous collision detection, robust stacking, or joints until implemented and tested.

## HLSL shader modules (planned)

- `PhysicsIntegrate.hlsl`
- `PhysicsBounds.hlsl`
- `PhysicsBroadphase.hlsl`
- `PhysicsPairFilter.hlsl`
- `PhysicsNarrowphase.hlsl`
- `PhysicsContactGeneration.hlsl`
- `PhysicsSolver.hlsl`
- `PhysicsPositionCorrection.hlsl`
- `PhysicsFinalize.hlsl`

Each pass must document SRV/UAV bindings, dispatch dimensions, required resource transitions, and synchronization dependencies. Avoid UAV read/write races; use separate passes or ping-pong buffers where necessary.

## DX12 backend responsibilities

Target modules:

```text
include/XWe/Physics/
  PhysicsWorld.hpp
  PhysicsObject.hpp
  PhysicsObjectID.hpp
  PhysicsShape.hpp
  PhysicsMaterial.hpp
  PhysicsObjectLink.hpp
  PhysicsState.hpp
  IPhysicsBackend.hpp
  DX12/DX12PhysicsBackend.hpp
  DX12/DX12PhysicsBuffers.hpp
  DX12/DX12PhysicsPipeline.hpp
  DX12/DX12PhysicsDescriptors.hpp
  DX12/DX12PhysicsReadback.hpp
src/physics/
  PhysicsWorld.cpp
  PhysicsObjectLink.cpp
  dx12/DX12PhysicsBackend.cpp
  dx12/DX12PhysicsBuffers.cpp
  dx12/DX12PhysicsPipeline.cpp
  dx12/DX12PhysicsReadback.cpp
shaders/physics/
  PhysicsIntegrate.hlsl
  PhysicsBounds.hlsl
  PhysicsBroadphase.hlsl
  PhysicsPairFilter.hlsl
  PhysicsNarrowphase.hlsl
  PhysicsContactGeneration.hlsl
  PhysicsSolver.hlsl
  PhysicsPositionCorrection.hlsl
  PhysicsFinalize.hlsl
```

Treat this tree as proposed; reconcile it with existing repository layout before adding files. Reuse engine DX12 device, command queue, descriptor allocator, shader compiler, and fence conventions rather than duplicating infrastructure.

## Synchronization and lifetime

- Track resource states per pass and issue explicit transitions/UAV barriers where required.
- Use fences to protect buffer reuse and destruction.
- Do not overwrite GPU buffers still referenced by in-flight work.
- Resize buffers through safe deferred replacement; preserve valid state or report controlled capacity failure.
- Readback uses staging resources and asynchronous completion; avoid per-frame full-world blocking maps.
- Device loss and backend initialization failures must return structured errors.

## Fixed-step simulation

- Configurable fixed dt, default target 1/60 s.
- Accumulator with a configurable maximum substep count.
- Explicit overload policy (drop excess accumulated time or pause simulation) and telemetry; no unbounded catch-up.
- Separate render interpolation from authoritative physics state.
- Tests for timestep stability and pause/resume behavior.

## Scope for 0.5.1

### In scope

- Custom DX12 compute backend and HLSL pass infrastructure
- Generational body handles and Entity ↔ PhysicsObject association
- Static/dynamic/kinematic primitive bodies
- Box, sphere, capsule, plane collision coverage as feasible and clearly bounded
- Broadphase, narrowphase, contact generation, basic rigid-body solver
- Gravity, forces, impulses, friction and restitution
- Fixed timestep, GPU synchronization, selective readback
- Collision filtering/layers
- Debug bounds/contact visualization and counters
- CPU reference tests for small deterministic scenarios, GPU integration tests, stress/overflow tests
- DX12 capability/device checks and documented failure modes

### Explicitly deferred

- PhysX/Jolt integration (not used)
- Soft bodies, fluids, cloth
- Full ragdoll/joint graph and articulated constraints
- Destruction/fracture system
- Arbitrary mesh collision and robust continuous collision detection
- GPU-authoritative gameplay/network replication
- Cross-GPU bitwise determinism
- Vulkan compute backend parity
- Coupling physics to DXR acceleration structures as a required dependency

## Testing and acceptance criteria

- Handle generation rejects stale IDs after destroy/reuse.
- Create/destroy/update command ordering is validated under in-flight GPU work.
- Unit tests cover shape bounds, filtering, material combination, fixed-step accumulator, and CPU-side lifecycle.
- GPU tests cover free fall, resting contact, sphere/box collision, restitution, friction, kinematic interaction, and collision-layer rejection.
- Contact/pair buffer capacity overflow is detected and surfaced; no silent memory corruption.
- Stress benchmark reports active bodies, candidate pairs, contacts, solver iterations, GPU pass timings, readback latency, and overflow counts.
- Validate correctness on at least two DX12-capable GPU vendors where available; document tested hardware and limitations.
- No synchronous full-world readback in the normal simulation loop.
- CMake configure/build and existing test suite remain green; add a dedicated physics test target.

## Suggested implementation sequence

1. Inspect and reuse current DX12 abstractions; establish shader compilation and resource binding conventions.
2. Add PhysicsObjectID, descriptors, CPU lifecycle, and Entity link tests.
3. Implement GPU buffers, command queueing, fences, and a minimal integration pass.
4. Add bounds and broadphase, then pair filtering.
5. Implement supported narrowphase contacts and diagnostic visualization.
6. Add solver iterations, friction/restitution, and position correction.
7. Add selective readback, fixed-step orchestration, capacity handling, and profiling.
8. Run correctness/stress matrix; document exact supported behavior and limitations.

## Release gate

0.5.1 is ready only when the custom backend is usable through the engine API, GPU work is correctly synchronized and lifetime-safe, the documented primitive scenarios pass automated tests, capacity failures are observable, and the performance/correctness limits are published. Merely compiling HLSL or dispatching compute shaders does not qualify as a completed physics backend.

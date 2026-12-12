# XWe 0.5.0 — Gameplay Foundation

## Status

**Planning/specification commit; no runtime implementation is claimed by this document.**

Target branch: `release/0.5.0`  
Baseline: `release/0.4.6`

0.5.0 establishes the smallest reusable gameplay foundation for the intended story-driven military FPS/co-op project. It is not a campaign, destruction, AI, or networking release.

## Goals

- Introduce a renderer-independent World / Entity / Component foundation.
- Define deterministic ownership and lifecycle rules.
- Add world serialization with versioned data.
- Provide input and camera abstractions usable by standalone runtime and editor.
- Establish a physics interface without committing gameplay code to a particular physics vendor.
- Build a minimal first-person controller as a sample consumer.
- Keep public C++ APIs readable, explicit, and one operation per line.

## Non-goals

- Full Unreal-style ECS or reflection system.
- Production character animation or Euphoria-like active ragdoll.
- Structural building destruction or per-brick simulation.
- AI squad tactics, mission/campaign authoring, or co-op networking.
- Claiming DX12/Vulkan parity or changing existing backend behavior.
- Creating empty DLLs merely to reserve names.

## Proposed source layout

```text
include/XWe/Gameplay/
  Entity.hpp
  Component.hpp
  World.hpp
  TransformComponent.hpp
  WorldSerializer.hpp
include/XWe/Input/
  InputTypes.hpp
  InputSystem.hpp
include/XWe/Camera/
  Camera.hpp
  CameraController.hpp
include/XWe/Physics/
  PhysicsTypes.hpp
  IPhysicsWorld.hpp
  PhysicsWorldConfig.hpp
include/XWe/Gameplay/Controllers/
  FirstPersonController.hpp

src/gameplay/
  Entity.cpp
  World.cpp
  WorldSerializer.cpp
  TransformComponent.cpp
src/input/
  InputSystem.cpp
src/camera/
  Camera.cpp
src/physics/
  PhysicsWorldConfig.cpp
src/gameplay/controllers/
  FirstPersonController.cpp
tests/gameplay/
  WorldLifecycleTests.cpp
  SerializationTests.cpp
  TransformTests.cpp
  InputMappingTests.cpp
  PhysicsContractTests.cpp
```

Names are proposed. The implementation must first inspect and reuse existing types rather than introduce duplicates.

## API contracts (design target)

### Entity and component ownership

- An Entity is a stable world-local handle, not a raw pointer.
- Entity handles include an index and generation to reject stale references.
- World owns entities and components.
- Components are value-owned or uniquely owned by World; ownership must be documented per type.
- Destroying an entity invalidates its handle and removes its components safely.
- No component stores an owning raw pointer to World.
- Component iteration must not silently invalidate references; mutation during iteration has an explicit policy.

Illustrative API (not implemented):

```cpp
namespace XWe::Gameplay {

struct EntityId {
    std::uint32_t index = 0;
    std::uint32_t generation = 0;

    bool IsValid() const noexcept;
};

class World {
public:
    EntityId CreateEntity();
    bool DestroyEntity(EntityId entity);
    bool IsAlive(EntityId entity) const noexcept;
    void Clear();
};

}
```

Do not add templates/reflection until concrete use cases and ABI boundaries are settled.

### Transform

- Translation, rotation, and scale are represented with the engine's established math types.
- Local and world transforms have explicit semantics.
- Parent-child hierarchy is deferred unless an existing scene graph can be reused.
- Transform update and serialization order are documented.

### Serialization

- Format has a schema/version field.
- Entity references are resolved only after entity records are loaded.
- Unknown optional fields may be skipped; unsupported major versions fail with a useful error.
- Save writes to a temporary file and replaces the target only after successful completion.
- Corrupt input must return an error; no partial live-world mutation.
- Asset references use stable project-relative identifiers, never absolute machine paths.

### Input

- Gameplay code consumes semantic actions (Move, Look, Jump, Sprint), not platform key codes.
- Bindings are configurable and serializable.
- Input sampling is separated from gameplay update.
- Editor input capture/focus must prevent accidental gameplay input leakage.

### Camera

- Camera exposes view/projection parameters through renderer-independent math.
- First-person controller owns camera intent, not renderer resources.
- Resize/FOV/aspect updates are explicit.
- Editor viewport and runtime camera can share camera math without sharing lifecycle ownership.

### Physics abstraction

- Public API contains no DirectX, Vulkan, or vendor-specific physics types.
- Fixed-step simulation policy and accumulator are owned by the physics runtime.
- Queries (raycast, sweep, overlap) have explicit filtering and result semantics.
- Physics backend selection is a runtime/configuration decision only after a concrete backend exists.
- 0.5 may land the contract and a test fake; it must not advertise a functional physics backend if none is integrated.

## CMake and module strategy

Do not create `xwephysics.dll` as an empty placeholder.

First add a real source target only when its exported contract and implementation are coherent. Candidate initial target:

- `xwe_gameplay`: World, Entity, Transform, serializer, controller contracts.
- Existing `xwe_core`, `xwe_render`, and `xwe_dx` remain as-is until their current dependency/API boundaries are audited.

If the public ABI crosses DLL boundaries, use the project's export macros, avoid STL containers in C ABI, and define allocator/ownership rules. Prefer C++ API for engine-internal modules and a narrow versioned C ABI for editor/plugin interop.

## Incremental implementation order

1. Audit current math, scene, resource, and export types; write a short reuse/migration note.
2. Implement generation-safe EntityId and World lifecycle.
3. Implement Transform component and basic world iteration.
4. Add unit tests for create/destroy/stale handles/clear.
5. Add versioned serializer and round-trip/corruption tests.
6. Add semantic input action mapping and focus/capture tests.
7. Add renderer-independent camera.
8. Define physics contracts and a fake test implementation.
9. Implement a minimal first-person controller against interfaces.
10. Integrate one sample scene and editor/runtime lifecycle without blocking the Qt UI thread.
11. Document actual Windows/MSVC build and smoke-test evidence.

## Acceptance criteria

- Creating, destroying, and reusing entities never revives a stale generation handle.
- Component access on invalid/dead entities fails safely and predictably.
- World clear leaves no accessible prior entities.
- Transform serialization round-trips within defined floating-point tolerance.
- Serializer rejects unsupported major schema versions and malformed files without mutating the active World.
- Input actions can be rebound without recompiling gameplay code.
- Editor focus/capture prevents unwanted runtime input.
- Camera projection responds correctly to viewport resize and invalid dimensions are handled.
- Physics interface can be exercised by a fake backend in unit tests; no backend is falsely reported as available.
- First-person controller can run in a sample scene without direct DX12/Vulkan calls.
- Debug/Release Windows x64 build and tests are recorded before marking 0.5.0 implemented.

## Dependency direction

```text
xwe_gameplay -> engine math / core types
xwe_gameplay -> input abstractions
controller -> gameplay + input + camera + physics interfaces
physics implementation -> physics interface
renderer backends -> renderer interface (not gameplay ownership)
editor -> versioned runtime/editor bridge
```

Gameplay must not depend on `xwedx12` or `xwevk`.

## Release evidence checklist

- [ ] API and ownership review
- [ ] Windows x64 Debug build
- [ ] Windows x64 Release build
- [ ] Unit tests for entity lifecycle
- [ ] Serialization round-trip and failure tests
- [ ] Input mapping/focus tests
- [ ] Sample first-person scene smoke test
- [ ] DLL dependency audit
- [ ] README/release notes distinguish implemented from deferred features

## Deferred roadmap

- 0.6: skeletal animation and character dynamics (active-ragdoll research/prototype).
- 0.7: fracture assets, structural graph, damage propagation, debris budgets, persistent destruction.
- 0.8: perception, navigation, squad AI, mission objectives and scripting.
- 0.9: authoritative co-op sessions, AI/destruction replication and reconnect.
- 1.0: campaign vertical slice with a few polished missions; expand mission count only after the slice is stable.

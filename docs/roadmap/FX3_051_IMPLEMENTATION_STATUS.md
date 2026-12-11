# FX3 0.5.1 — Implementation Status (starter slice)

## Implemented in repository

- Initial UE-inspired Win32 editor shell (xwe_editor): toolbar, World Outliner selection, viewport grid, Details panel, Content Browser and status bar; enabled by XWE_BUILD_EDITOR (ON by default). See docs/roadmap/FX3_051_EDITOR_STATUS.md for precise scope.

- `PhysicsObjectID` index/generation handles and a CPU-side descriptor/state registry.
- Primitive descriptors for box, sphere, capsule and horizontal plane; static/dynamic/kinematic classification.
- Packed 48-byte CPU↔HLSL body ABI, active-slot enumeration, snapshot upload and state application.
- Custom DX12 compute backend: compute queue/list, root signature, CS PSO, structured SRV/UAV descriptors, upload/default/readback resources, resource transitions, UAV barrier and fence.
- HLSL gravity/velocity integration, pairwise bounding-sphere contact response, approximate restitution/friction and +Y static-plane collision.
- Engine-facing `DX12PhysicsWorld` implementing `IPhysicsWorld`, with create/destroy/state access, stepping and approximate raycast.
- Engine initialization/update/shutdown callbacks and starter WASD/action polling.
- Opt-in Win32 physics sandbox, CMake target and registry smoke test.

## Known limitations (do not treat as finished engine features)

- GPU collision search is brute-force O(N²); no spatial grid or sweep-and-prune yet.
- Box/capsule contact is represented by bounding spheres; plane is axis-aligned +Y.
- Collision masks/layers are not yet applied in compute collision pairs; raycast layer filtering is applied.
- Trigger volumes, joints/constraints, angular dynamics, CCD, sleep, mesh collision, ragdoll and fracture are not implemented.
- Physics step performs full CPU upload and blocking fence/readback each call; this is correctness-first and limits throughput.
- Engine renderer does not yet draw ECS/physics transforms or expose scene/material/mesh submission to the game callback. Sandbox is simulation/API starter, not a complete visible game scene.
- Runtime build and GPU validation must be done on Windows with DX12 hardware; no such build was run in this authoring environment.

## Immediate next work

1. Build Debug and Release on Windows; fix compiler/DXC/debug-layer findings.
2. Add GPU integration tests for gravity, ground contact, sphere collisions, static/kinematic interactions and readback.
3. Add scalable broadphase, collision masks and trigger/query semantics.
4. Move to asynchronous buffered readback and eliminate per-step CPU blocking.
5. Add scene/render submission, camera controller, capsule character controller and game-facing input remapping.
6. Connect editor viewport/outliner/inspector to actual DX12 renderer and ECS; implement editable transforms, scene serialization, assets and play-in-editor. Current editor is a shell, not a complete UE-style editor.
6. Add joint constraints only after broadphase/narrowphase and solver contracts stabilize.

# XWe 0.5.0 implementation status

Branch: `release/0.5.0`

This page separates landed code from roadmap-only concepts. No Windows build or test run is claimed in this environment.

## Implemented in this branch

- `xwe_gameplay` shared-library target added to CMake under `XWE_BUILD_ENGINE`.
- Generation-tagged `EntityId` handles.
- World entity creation/destruction, liveness checks, count and clear.
- Type-indexed component storage with `Emplace<T>`, `Get<T>`, and `Remove<T>`.
- Component cleanup on entity destruction.
- Generation invalidation on entity reuse and World::Clear.
- Lightweight Transform data type.
- Semantic gameplay action frame contract.
- Renderer-independent camera settings and resize/aspect handling.
- Renderer-agnostic physics query/interface contract.
- Opt-in smoke test target: `-DXWE_BUILD_GAMEPLAY_TESTS=ON`.

## Additional scripting foundation\n
- Native-call scripting runtime in `xwe_script`: thread-safe native registry, named registration/unregistration, direct synchronous engine callback invocation, and a small line-oriented script executor.
- Custom XWS syntax: `let name = literal;` declarations and `native Engine.Function(args);` direct native calls; local variables can be passed as arguments. Literals support strings (basic escapes), booleans, null, integers, and floating-point values.
\n## Not implemented yet

- Entity hierarchy, reflection, archetype ECS, systems scheduler.
- World/scene serialization and schema migration.
- Platform input binding/device implementation.
- Camera matrices, camera controller, FPS pawn integration.
- Concrete physics engine backend and fixed-step integration.
- Navigation, AI, animation, active ragdoll, fracture/destruction.
- Mission/campaign authoring and runtime.
- Multiplayer/co-op transport, authority and replication.
- Editor integration and game runtime embedding.

## Build and smoke test (Windows x64)

Configure with the existing required DXC path and add:

```powershell
-DXWE_BUILD_GAMEPLAY_TESTS=ON
```

Then build and run:

```powershell
cmake --build build --config Release --target xwe_gameplay xwe_gameplay_smoke
ctest --test-dir build -C Release --output-on-failure
```

The test target is opt-in. Record actual MSVC/compiler and test results before calling the milestone validated.

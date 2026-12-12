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
- `xwe_script` SDK now includes a source compiler, versioned XWB binary serializer/loader, bounded stack VM, native registry, and `EngineScriptSDK` compile/execute facade.
- XWS source subset: `let name = literal;` and `native Engine.Function(args);`; locals and literal arguments; strings (basic escapes), booleans, null, integers and floating-point values.
- XWB v1 validates magic/version, constant tags, opcodes, table limits, truncation and trailing data; VM has instruction/local/native-argument limits and reports source lines.
- Opt-in `XWE_BUILD_SCRIPT_TESTS` adds compiler → XWB roundtrip → VM/native-call smoke coverage. It has not been run in this environment.
\n## Native C++ Engine SDK

- Added the distinct `xwe_sdk.dll` target and public `XWe/SDK.hpp` umbrella header.
- Added native plugin ABI contracts, DLL load/unload lifecycle, ABI version validation and named engine-service registry.
- Added `XWE_BUILD_SDK_TESTS` opt-in smoke test for service registration/query/unregistration.
- Dynamic module loading is available to DLLs exporting the documented module entry points; existing engine DLLs are not automatically plugin-enabled.
- Dependency ordering, hot reload, isolation and service ownership cleanup remain future work. Windows/MSVC validation is pending.

## Not implemented yet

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

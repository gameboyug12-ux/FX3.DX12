# Native static Engine SDK

## Public companion headers

- `include/XWe/EngineSDK.hxx`: umbrella include.
- `include/XWe/SDKTypes.hxx`: ABI/version constants, POD math types, handles,
  status enums, views and callback typedefs.
- Existing module headers under `include/XWe/` remain the authoritative APIs
  for their subsystem-specific functions and interfaces.

## Linking

Use CMake target dependencies where possible: this propagates include paths and
transitive static archives. For a manual MSVC link, link the subsystem .lib
archives generated in `build/lib/<Configuration>`; static dependencies are not
automatically merged into one archive. Keep compiler, CRT, architecture and
configuration consistent between engine and game.

## Build

```powershell
cmake -S . -B build-sdk -DXWE_BUILD_STATIC_ENGINE=ON -DXWE_SDK_INSTALL=ON
cmake --build build-sdk --config Release --target xwe_engine_sdk --parallel
cmake --install build-sdk --config Release --prefix build-sdk/package
```

## ABI notes

The SDK types header avoids engine-private classes and uses fixed-width scalar
types for basic handles and POD records. Do not pass STL containers or
ownership-bearing C++ objects across independently compiled binary boundaries;
use subsystem API headers, pointer+size views, explicit allocator ownership,
and versioned interfaces. Static archives are toolchain/CRT-specific and are
not a universal binary ABI.

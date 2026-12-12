# Build and dependencies

## Target environment

Windows x64, Visual Studio 2022 (Desktop C++ workload), Windows SDK, CMake 3.24+, and DXC. Qt 6.5+ MSVC x64 is optional for the Qt editor. Individual targets may require additional dependencies; consult their CMake options and target-specific documentation.

## Clean configure/build

From a Visual Studio 2022 Developer PowerShell at repository root:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

Use the documented target-specific switches when building only the engine DLL, renderer, editor or asset tools. Do not assume options from another release branch remain valid; inspect current CMake cache/options and README for the branch.

## DXC

DXC must be discoverable by the project's configured mechanism (PATH or explicit CMake cache variable, where supported). Record the exact DXC version. Shader-model targets must match intrinsic availability and runtime capability. A successful C++ build is not evidence that every HLSL shader compiled or passed DXIL validation.

## Reproducibility

A release build record should capture:
- commit SHA and clean/dirty status;
- generator, compiler/toolset, SDK, CMake, DXC versions;
- relevant CMake options;
- dependency versions and hashes;
- configure/build logs;
- test results and artifact checksums.

## Clean-room validation

Perform a build from a fresh checkout in a clean Windows environment with only documented prerequisites. Verify the produced binaries launch and required assets/shaders are located without relying on developer-machine paths or environment variables.

## Dependency policy

- Pin or constrain versions for build-critical dependencies.
- Track licenses and redistribution obligations.
- Avoid downloading unverified binaries in build scripts.
- Fail with actionable messages when required tools are missing.
- Keep optional components opt-in and ensure their absence does not break core configuration.

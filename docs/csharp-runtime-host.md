# XWe C# Runtime Host (experimental)

This adds a native C++ hosting layer for Microsoft's .NET CoreCLR via hostfxr.
It is **not a reimplementation of the CLR or Mono**. The CLR/JIT, GC, metadata
loader, exception machinery and BCL remain supplied by the installed .NET runtime.
XWe owns initialization, native API surface, engine lifecycle and interop policy.

## Requirements

- Windows x64
- CMake 3.24+
- Visual Studio 2022 C++ workload
- .NET 8 runtime (SDK is needed to build managed assemblies)
- A runtimeconfig file matching the target framework

## Build

Configure with the DXC path required by the engine:

```bat
cmake -S . -B build -A x64 -DDXC_EXECUTABLE="C:/XWe0.2/cmp-utils/dx/bin/x64/dxc.exe" -DXWE_BUILD_CSHARP_RUNTIME=ON
cmake --build build --config Release
```

The native hosting DLL is emitted as `build/engine/xwe_managed_runtime.dll`.

## Native API

- `XWeManagedRuntimeInitialize(runtimeconfig)`: loads hostfxr and initializes CoreCLR.
- `XWeManagedRuntimeGetFunctionPointer(assembly, type, method, delegateType, &ptr)`: resolves a static managed method to a native-callable function pointer.
- `XWeManagedRuntimeShutdown()`: closes the hostfxr context. CoreCLR is process-wide and cannot be safely unloaded/restarted; shutdown is not a CLR unload.

Delegate types must be assembly-qualified and have a blittable/native-compatible signature.
Use blittable arguments (integers, floats, pointers) for the initial ABI. Do not pass
managed strings, arrays, arbitrary objects or exceptions directly across the native ABI.

## Safety and limitations

- Experimental hosting adapter; not yet a full scripting system.
- No Roslyn compiler embedding, script sandbox, hot reload, collectible AssemblyLoadContext,
  per-script GC, engine object bindings, or exception-to-engine logging bridge yet.
- The runtime must be initialized once per process and should not be repeatedly torn down.
- Load only trusted managed assemblies: CoreCLR hosting is not a security sandbox.
- API signatures and return codes are stable C ABI; C++ implementation uses hostfxr ABI.

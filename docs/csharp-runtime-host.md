# XWe C# Runtime Host — .NET 10

XWe embeds Microsoft's .NET 10 CoreCLR using hostfxr. This is a native C++ hosting adapter, not a custom reimplementation of CLR/Mono. .NET supplies JIT, GC, metadata loader, exception engine and BCL; XWe supplies engine lifecycle, native API and interop conventions.

## Requirements
- Windows x64
- CMake 3.24+
- Visual Studio C++ workload compatible with installed CMake
- .NET 10 SDK to build managed projects
- .NET 10 runtime (Microsoft.NETCore.App 10.x)
- DXC for existing shader compilation

## Build
cmake -S . -B build -A x64 -DDXC_EXECUTABLE="C:/XWe0.2/cmp-utils/dx/bin/x64/dxc.exe" -DXWE_BUILD_CSHARP_RUNTIME=ON
cmake --build build --config Release

Managed projects target net10.0; runtimeconfig requests Microsoft.NETCore.App 10.0.0. Install a current .NET 10 servicing runtime. Framework-dependent runtime roll-forward normally selects a compatible installed 10.0 servicing runtime.

## Native API
- XWeManagedRuntimeInitialize(runtimeconfig): loads hostfxr and initializes CoreCLR.
- XWeManagedRuntimeGetFunctionPointer(assembly, type, method, delegateType, &ptr): resolves a managed method to a native-callable pointer.
- XWeManagedRuntimeShutdown(): closes hostfxr context. CoreCLR is process-wide; this does not unload runtime and repeated init/shutdown cycles are not promised.

Use assembly-qualified delegate types and blittable/native-compatible signatures initially. Do not pass managed strings, arrays, arbitrary objects or exceptions across raw ABI.

## Scope and limitations
Experimental host adapter, not complete scripting. Roslyn compiler integration, sandbox, collectible AssemblyLoadContext/hot reload, engine object bindings, exception-to-engine logging, lifecycle scheduler and tests remain to be implemented.

Loading managed assemblies is not a security sandbox. Load only trusted scripts. hostfxr/nethost hosting APIs are governed by installed .NET runtime. hostfxr_close releases the host context but does not unload CoreCLR from process.

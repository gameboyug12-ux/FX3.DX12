# XWe C# / Native ABI

This layer provides a stable, C-shaped boundary for .NET P/Invoke over `xwe_sdk.dll`. It deliberately avoids exposing C++ classes, STL types, exceptions, RTTI, or compiler-specific vtables across the managed/native boundary.

## Public surface

- Native header: `include/XWe/SDK/CApi.h`
- Native implementation: `src/sdk/CApi.cpp`
- Managed wrapper: `managed/XWe.CS/NativeSdk.cs`
- Managed assembly: `xwe_cs.dll` (project `managed/XWe.CS/XWe.CS.csproj`, netstandard2.0)
- Native library: `xwe_sdk.dll`
- ABI version: `xwe_sdk_get_abi_version()`

All string parameters are UTF-8, all exported functions use C linkage and `__cdecl` on Windows, and errors are returned as status codes plus caller-owned UTF-8 buffers. Native opaque host handles are wrapped in a .NET SafeHandle. No native exception is permitted to cross the C ABI boundary.

The C ABI covers host creation/disposal, module load/unload/listing, service registration and lookup. Service pointers are borrowed native addresses; the provider owns their lifetime. C# must not treat these pointers as GC-managed object references.

## C# example

```csharp
using XWe;

using (var sdk = new NativeEngineSdk())
{
    sdk.LoadModule(@"engine\\modules\\audio.dll");
    foreach (string name in sdk.GetLoadedModules())
        System.Console.WriteLine(name);

    IntPtr audioService = sdk.QueryService("xwe.audio.v1");
    // The pointer is an opaque native interface. Use only its documented ABI.
}
```

Place `xwe_sdk.dll` beside the application executable or in a directory resolved by the Windows DLL loader. Build the managed API with:

```powershell
dotnet build managed/XWe.CS/XWe.CS.csproj -c Release
```

## Scope / distinction

This is a P/Invoke bridge for the native SDK host and currently published C ABI operations. It is **not** a CLR hosting implementation, does not load C# assemblies as native plugin DLLs, and does not marshal arbitrary managed objects into native services. Managed plugin lifecycle callbacks, GC-safe callback handles, and typed C# wrappers for every gameplay/rendering/physics subsystem require additional ABI contracts and a runtime host; they are not falsely represented as implemented here.

The native C++ module ABI remains separate. Native modules export the descriptor/factory/destroy functions documented in `XWE_NATIVE_CPP_SDK.md`.

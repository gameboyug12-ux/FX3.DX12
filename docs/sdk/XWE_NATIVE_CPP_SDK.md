# XWe Native C++ Engine SDK

The native Engine SDK is the public C++ integration layer for the engine DLL ecosystem. It is distinct from the XWS script SDK. The XWS compiler/VM is one consumer-facing subsystem; the native SDK exposes shared engine module contracts and service access.

## Build output and headers

- `xwe_sdk.dll`: module host, DLL ABI validation and service registry
- `include/XWe/SDK.hpp`: public umbrella header
- `include/XWe/SDK/EngineSDK.hpp`: C++ module ABI, service interface and host API
- `include/XWe/SDK/CApi.h`: stable C ABI for P/Invoke and other foreign-language consumers
- `src/sdk/CApi.cpp`: exception-contained C ABI implementation
- `managed/XWe.CS/NativeSdk.cs`: .NET SafeHandle/PInvoke facade
- `docs/sdk/XWE_CSHARP_ABI.md`: managed interop contract and scope
- `include/XWe/SDK/ModuleExports.hpp`: standard plugin export macro
- Existing subsystem headers (Gameplay, Input, Camera, Physics and Scripting) are included by the umbrella header.

CMake target: `xwe_sdk`. It is included in the common `engine/` runtime output directory.

## Module ABI

A native plugin implements `XWe::SDK::IEngineModule` and exports three C-linkage entry points:

- `XWeGetModuleDescriptor`
- `XWeCreateModule`
- `XWeDestroyModule`

Example:

```cpp
#include "XWe/SDK/ModuleExports.hpp"

static const XWe::SDK::ModuleDescriptor g_descriptor{
    XWe::SDK::ModuleAbiVersion, "sample.audio", "1.0.0", "local-build"
};

class SampleAudioModule final : public XWe::SDK::IEngineModule {
public:
    bool Initialize(XWe::SDK::IEngineServices& services, std::string& error) override {
        (void)error;
        return services.RegisterService("xwe.audio", this);
    }
    void Shutdown() noexcept override {
        // Unregister services and stop owned work before DLL unload.
    }
};

XWE_EXPORT_ENGINE_MODULE(SampleAudioModule, g_descriptor)
```

The host checks required exports and ABI version, invokes factory/initialize, tracks loaded module names, and calls Shutdown/destroy before FreeLibrary. Modules access engine facilities through named services supplied by the host. Service IDs should be namespaced and versioned by the subsystem owner.

## Important ABI guidance

This is a C++ plugin ABI and therefore assumes compatible compiler, CRT, architecture, build configuration and standard-library ABI across host and plugin. Do not pass ownership of STL containers or exceptions across independently built toolchain boundaries. Prefer opaque service interfaces and keep allocation/deallocation inside the owning module. For cross-toolchain and managed consumers, use the separately documented C ABI (`CApi.h`) rather than this C++ ABI. The C ABI currently covers the SDK host/module/service-registry operations; it is not a full typed wrapper for every engine subsystem.

The current host does not yet implement dependency manifests/order, automatic discovery, hot reload, isolation, or per-module service ownership cleanup. Modules must unregister their own services in Shutdown. Existing engine DLLs are not automatically converted into loadable SDK plugins merely by being built; each must export the module ABI or be explicitly integrated as a built-in.

## Smoke test

Configure:

```powershell
-DXWE_BUILD_SDK_TESTS=ON
```

Build and run `xwe_sdk_smoke` / CTest on Windows x64. This test covers service registry behavior only, not dynamic plugin loading.

# Windows build profiles

The repository provides two CMake presets:

## Win32 + DirectX 12

```powershell
cmake --preset win32-dx12
cmake --build --preset win32-dx12-release
```

This is the desktop Windows x64 build (Win32 windowing + native D3D12).

## GDK 2610 SDK-enabled build

```powershell
cmake --preset gdk-2610
cmake --build --preset gdk-2610-release
```

This enables GDK 2610 header/discovery and compile integration while retaining the Windows x64 host generator. The preset expects the SDK at:

`C:\Program Files (x86)\Microsoft GDK\261000\windows\include`

Override `XWE_GDK_ROOT` / `XWE_GDK_INCLUDE_DIR` if installed elsewhere.

**Important:** This preset is an SDK-enabled Windows build profile, not a certified Xbox console target. A real Xbox GDK build must be configured with the Microsoft GDK-supported Visual Studio platform/toolchain and target settings, and the engine still needs Xbox-specific platform implementations for windowing, input, swapchain/presentation, packaging, and deployment. The current GDK CMake module intentionally does not claim those are ported.

## GDK runtime module

When `XWE_ENABLE_GDK_2610=ON`, CMake also builds `xwe_gdk_platform` from
`src/platform/gdk/GDKPlatform.cpp`. It exposes `XWeGDKPlatformInitialize()`,
`XWeGDKPlatformShutdown()`, and an ABI version query in
`include/XWe/GDKPlatform.h`. Initialize it once early in process startup and
shut it down after engine services have stopped. The module uses the
`XGameRuntimeInitialize/Uninitialize` and `XGamePlatformInitialize/Uninitialize`
lifecycle APIs. The linked library list is configurable with
`XWE_GDK_LIBRARIES` to match the installed GDK version.

This is a concrete runtime/platform lifecycle integration, not yet a complete
Xbox HAL: title-specific window/input, Xbox DXGI swapchain/presentation,
suspend/resume, user/sign-in, storage, and packaging/deployment adapters remain
to be implemented and validated against an Xbox GDK target. The desktop Win32
renderer continues to use HWND and must not be selected as the Xbox presenter.

## Xbox Series X|S native target (GDK 2610)

Use the actual Scarlett GDK toolchain preset (not the desktop SDK-enabled preset):

```powershell
cmake --preset xbox-scarlett-gdk2610
cmake --build --preset xbox-scarlett-gdk2610-release --target xwedx12_gdk
```

This uses `cmake/gxdk_xs_toolchain.cmake`, Visual Studio's
`Gaming.Xbox.Scarlett.x64` platform, GDK edition `261000`, Xbox header and
Gen9 library paths, and `d3d12_x`. Desktop samples/editor/Win32 game targets
are disabled in this console profile. Microsoft documents the same custom
platform/toolchain pattern in its [CMake GDK sample](https://learn.microsoft.com/en-us/samples/microsoft/xbox-gdk-samples/cmakegdkexample/).

The new `xwedx12_gdk.dll` exports the **same XWe render-backend ABI** as the
desktop DX12 provider and creates a console D3D12 device without DXGI desktop
adapter enumeration or HWND references. It initializes Gaming Runtime through
`XGameRuntimeInitialize`; shutdown must happen only after all engine objects
have been released.

**Parity status:** this commit establishes shared backend selection/ABI and
console D3D12 device creation, not full Win32 renderer parity. The existing
`DX12Renderer` still owns a desktop HWND swapchain and the current backend ABI
only describes device create/destroy. A console presenter/swapchain, resize,
frame pacing, input and lifecycle hooks still need to be wired into a common
renderer interface and validated on a devkit. No Xbox build or devkit test was
run in this environment.

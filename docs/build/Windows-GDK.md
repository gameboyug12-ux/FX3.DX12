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

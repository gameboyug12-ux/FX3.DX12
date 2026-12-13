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

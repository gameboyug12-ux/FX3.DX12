# Supported platforms

## Declared development target

The repository documentation currently identifies:

- Windows 10/11 x64
- Visual Studio 2022 with Desktop C++ workload
- Windows SDK supplied with the selected Visual Studio installation
- CMake 3.24+
- DirectX Shader Compiler (DXC)
- Direct3D 12-capable adapter for hardware rendering
- Qt 6.5+ MSVC x64 is optional for the Qt editor path

This is a **documented target**, not a claim that every OS build, driver or GPU has been qualified.

## Capability tiers

| Tier | Requirement | Expected behavior |
|---|---|---|
| Native D3D12 | D3D12-capable adapter and current driver | Core rendering path; qualification required |
| DXR | Adapter/driver exposing required DXR capability | Ray tracing path only after capability checks |
| WARP/software fallback | Supported Windows WARP runtime | Use only where feature set permits; DXR must not be assumed |
| Qt editor | Compatible Qt 6 MSVC x64 install | Optional editor UI |
| Win32 fallback editor | Windows SDK/MSVC | Available only if configured/built by current project setup |

Do not infer DXR support from a GPU name alone. Query feature levels and ray-tracing tiers at runtime.

## Qualification record

For each release, record:
- Windows edition/build
- CPU and RAM
- GPU model, driver version and DXR tier
- MSVC toolset and Windows SDK
- CMake and DXC version/hash
- Qt version if used
- test outcome and known driver-specific issues

Linux, macOS and ARM64 are not declared supported by this documentation. Xbox Series X|S and PlayStation 5 are **planned ports only**; see [Console Portability](CONSOLE_PORTABILITY.md). No console SDK builds, devkit tests or certification have been completed, and they must not be advertised as supported.

# FX3.DX12 — Renderer platform coverage plan

This is the intended cross-platform provider architecture for the Common Rendering ABI v2. ABI backend IDs are contracts; an ID alone is not a compiled or validated platform implementation.

## Platform/backend mapping

| OS / target | Preferred provider | Notes |
|---|---|---|
| Windows 11 x64 | D3D12; Vulkan fallback | Native DX12 feature path and Vulkan portability path |
| Linux x86-64 / ARM64 | Vulkan | Loader/ICD supplied by distribution or GPU vendor |
| Android | Vulkan; GLES fallback | Android surface + lifecycle integration; Vulkan is primary |
| macOS | Metal native or Vulkan via MoltenVK | MoltenVK requires Vulkan portability enumeration/subset handling and packaged runtime |
| iOS / iPadOS | Metal native or Vulkan via MoltenVK | UIKit layer/surface, app signing, entitlement and App Store packaging constraints |
| Xbox Series X\|S / Xbox One family | Xbox GDK provider | Requires licensed Microsoft SDK, platform-specific build and devkit |
| PlayStation 5 | Sony GNM/GNMX provider | Requires authorized Sony SDK and devkit |
| PlayStation 4 | Sony GNM/GNMX provider | Separate platform-specific implementation and SDK; not interchangeable with PS5 |

## Provider design

- Keep engine-facing rendering calls on ABI v2; providers are platform-specific implementations behind the same table.
- D3D12 serves Windows and can share concepts with Xbox, but Xbox must use its GDK provider and SDK—not desktop D3D12 DLL assumptions.
- Vulkan provider covers Windows/Linux/Android and Apple through MoltenVK where permitted. MoltenVK is a translation layer over Metal, not a native Vulkan driver.
- Native Metal can be implemented as a separate provider to avoid translation overhead and to access Apple-specific capabilities.
- Android GLES is a compatibility fallback; feature parity with Vulkan is not implied.
- PS4 and PS5 need distinct gated providers and capability profiles. Console backend IDs are not promises of ABI/source compatibility.
- Use capability queries and explicit unsupported results; avoid pretending unsupported ray tracing, mesh shaders, async queues, or presentation modes exist.

## Build gating

Desktop/mobile public provider targets should be gated by platform and SDK detection. Console targets must remain OFF by default and only configure when the corresponding authorized SDK/toolchain is present. Never attempt to compile console source files using desktop SDKs.

## Status

Current work extends ABI v2 backend identifiers and documents the mapping. Existing implementation is still a contract/validator plus legacy Vulkan bootstrap; it does **not** yet deliver complete Metal, Android Vulkan/GLES, Windows Vulkan/D3D12 ABI-v2, or console provider implementations. No Apple, Android, Windows, Linux, Xbox or PlayStation matrix build was run in this change.

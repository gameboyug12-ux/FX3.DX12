# Vulkan + MoltenVK backend

FX3 uses the existing Vulkan provider source (`src/vulkan/VulkanBackend.cpp`) for Vulkan-capable hosts. On Apple, optional `xwe_moltenvk` is built from that provider and links the Vulkan loader imported target (`Vulkan::Vulkan`); the loader must resolve MoltenVK at runtime (typically installed/configured with the LunarG Vulkan SDK for macOS or an app-bundled MoltenVK deployment).

## CMake
- `XWE_BUILD_VULKAN_BACKEND=ON`: generic `xwevk` provider if `find_package(Vulkan)` succeeds.
- On Apple, `XWE_BUILD_MOLTENVK_BACKEND=ON`: separate `xwe_moltenvk` provider target.

The provider now checks/enables `VK_KHR_portability_enumeration` at instance creation and `VK_KHR_portability_subset` on physical devices that advertise it. These are required for conformant enumeration/creation of portability implementations such as MoltenVK. Runtime device enumeration and surface/present support still depend on the app creating the appropriate platform surface and bundling/configuring the loader and ICD.

The current plugin implements the repository's legacy `XWeRenderBackendApi` device bootstrap interface, not the full Common Rendering ABI v2 resource/command/swapchain table. This work therefore adds a MoltenVK-capable Vulkan bootstrap provider, not a complete ABI-v2 backend. macOS build/runtime validation was not run here; use an Apple machine with the Vulkan SDK/MoltenVK installed.
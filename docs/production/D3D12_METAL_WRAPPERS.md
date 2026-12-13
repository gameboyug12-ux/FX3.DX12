D3D12 and Metal ABI-v2 wrappers

The wrappers provide a small C++ facade over a provider's exported XWeRhi2Api function table. They validate ABI version/table completeness and enforce expected backend identity.

- Public facade: include/XWe/Rendering/BackendWrapper.hpp
- D3D12 helper: ValidateD3D12Backend(api)
- Metal helper: ValidateMetalBackend(api)
- CMake targets are platform-gated: xwe_rhi2_d3d12_wrapper on Windows and xwe_rhi2_metal_wrapper on Apple.

These are ABI table wrappers/adapters, not complete GPU providers. They do not create native devices, resources, command encoders/lists, pipelines, or swapchains. The provider must supply a conforming API table. Native implementations and platform build/test remain outstanding.

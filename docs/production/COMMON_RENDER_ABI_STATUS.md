# Common rendering ABI and abstraction status

The stable C ABI in `include/XWe/CommonRenderABI.h` is the plugin boundary. Backend modules expose a `XWeRhiGetApiFn` table. Consumers can use the C++ RAII wrapper in `include/XWe/Rendering.hpp`.

Current ABI v1 includes device creation/destruction, frame begin/end and idle wait. This is deliberately a bootstrap interface, not a complete renderer abstraction. It does not yet define resource handles, buffer/texture creation, command lists, synchronization primitives, swapchain/present, descriptor binding, pipeline creation, render graph, transient allocator, residency or async transfer.

Backend enum values are identifiers only. Defining GNM/PS5 or D3D12/Xbox identifiers does not mean those backends are implemented or licensed. PS5/Xbox implementation requires approved platform SDKs, devkits, platform-specific window/swapchain and memory systems, and validation on hardware. Dynamic module loading is optional and may be unavailable in console sandbox; host applications should link/register the backend API table statically there.

ABI consumers must validate table version/size and keep the provider module alive until all devices are destroyed. Do not mix C++ STL types across the ABI boundary.

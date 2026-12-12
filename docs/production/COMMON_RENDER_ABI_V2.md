# Common Rendering ABI v2 — portability contract

This introduces a side-by-side ABI v2 contract; ABI v1 remains untouched.

## Backend identities
- D3D12: desktop Windows
- Vulkan: supported PC/Linux targets
- Xbox GDK: Xbox Series backend built with licensed Xbox GDK
- PS5 GNM: PS5 backend built with Sony authorized SDK
- WebGPU provider
- Null: headless validation/test provider

## Contract
- C-compatible boundary: fixed-width integers, POD descriptors, opaque 64-bit handles and function pointers. No STL, C++ classes, exceptions, bool or allocator ownership crosses it.
- Descriptor structs carry struct_size. Providers reject undersized descriptors and unknown mandatory flags.
- Handles are provider/device scoped; zero is invalid and values are never inspected or serialized by clients.
- Bytecode/layout blobs are borrowed for the call unless a provider documents otherwise.
- Fence values are monotonically increasing per device queue; timeout is nanoseconds.
- Destroy GPU-used objects only after queued use completes; fence/wait_idle provide synchronization.
- platform_window is opaque and interpreted by the selected provider.
- Provider/table lifetime outlives created devices and objects. Console builds should prefer static provider registration; do not assume dynamic module loading.
- Unsupported functionality returns XWE_RHI2_ERROR_UNSUPPORTED; do not silently emulate weaker semantics.

## Status and platform caveat
This commit defines and validates the portable contract, not vendor implementations. Xbox GDK and PS5 SDK headers, link libraries, devkits and platform CI were unavailable. Backend enum values are identifiers only and do not claim a working console port. Add provider sources in separately gated targets after authorized SDK integration.

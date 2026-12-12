# Common OS ABI + Render ABI portability status

These are **host-buildable ABI contracts and validation entry points**, not finished console platform ports.

## OS ABI v1
- C-compatible versioned function table: aligned allocation/free, monotonic clock, sleep,
  UTF-8 file existence/module loading, symbol lookup/unload, CPU count and page size.
- Host implementation currently delegates to existing XWeHAL and native Windows/POSIX routines.
- Xbox/PS5 must provide separately approved SDK-backed implementations for filesystem/module
  semantics, memory heaps, async IO, threading, input, suspend/resume and platform services.
- Dynamic module loading may be restricted or unavailable in console sandbox; use statically
  registered platform/backend modules where policy requires it.

## Render ABI v1
- Backend-neutral versioned C function table with backend id, device creation/destruction,
  begin/end frame and idle synchronization.
- D3D12 and Vulkan ids are represented; GNM is reserved as the PS5-specific backend identity.
- Xbox should use an Xbox SDK-supported D3D12 backend implementation. PS5 needs a Sony SDK/GNM
  backend implementation; no D3D12 source compatibility is implied.
- This v1 table is intentionally a bootstrap contract. It does not yet expose resource creation,
  command lists, descriptors, fences, swapchains, pipelines, shader compilation, residency or
  presentation. It is insufficient to render a game until extended and implemented.

## Build and claims
The common ABI source can be host-compiled as part of xwehal/xwe_render once wired into CMake.
Console SDK builds, native backend modules, devkit tests and certification are not present here.
List console platforms as planned until those artifacts and test results exist.

# Xbox and PlayStation 5 portability plan

**Status: architecture/planning only. No console SDK build, port or certification is claimed.**

## Important platform constraints

Xbox Series X|S and PlayStation 5 development requires platform-holder approval, registered developer access,
the proprietary SDK/toolchain, hardware/devkits and platform-specific agreements. Public GitHub CI cannot
build or validate those targets using the private console SDKs. Do not commit SDK headers, libraries,
keys, devkit credentials or proprietary binaries.

The existing branch is Windows/MSVC/D3D12-oriented. Its current renderer and Win32 integration are not
automatically portable to consoles. Xbox uses a Microsoft console-specific development environment and
platform API surface; PS5 uses Sony's proprietary SDK and graphics/API integration. Similar concepts or
DirectX-family APIs do not imply source or binary compatibility.

## Recommended engineering route

1. **Separate platform-neutral engine core**
   - world/chunk coordinates, scene graph, ECS/gameplay, resource handles, serialization, jobs and math;
   - no HWND, Win32, DXGI, D3D12 device or filesystem assumptions in public core interfaces.
2. **Define narrow platform services**
   - window/display and input;
   - filesystem/mounts and asynchronous IO;
   - memory allocation/heaps;
   - threading/job scheduler;
   - timers, audio, networking and telemetry;
   - GPU device, command queues, fences, descriptors, resources and presentation.
3. **Renderer abstraction**
   - backend-neutral resource descriptions and render graph;
   - explicit capability discovery (ray tracing, formats, residency, async compute);
   - D3D12 PC backend remains one implementation;
   - Xbox backend must be implemented and validated against approved Xbox SDK;
   - PS5 backend must be separately implemented against approved Sony SDK (do not assume DX12 source ports).
4. **Streaming/residency**
   - platform-aware memory budgets and allocation classes;
   - async IO and GPU upload scheduling;
   - eviction and pressure callbacks;
   - no PC assumptions about available RAM/VRAM or storage throughput.
5. **Console validation**
   - devkit integration, profiling, crash dumps, suspend/resume, storage lifecycle,
     controller/input, thermal/performance budgets and platform compliance/TCR/TRC requirements.
6. **Release**
   - private SDK CI runners with access controlled to authorized team members;
   - separate platform branches/configurations and binary packaging;
   - console release only after platform-holder certification.

## Alpha milestones

- **A0:** core/platform dependency audit and compile-time platform boundary.
- **A1:** portable core builds in a public host test configuration; PC DX12 continues working.
- **A2:** approved Xbox SDK prototype and devkit smoke tests.
- **A3:** approved PS5 SDK prototype and devkit smoke tests.
- **A4:** streaming, renderer feature parity decisions and performance profiling on both devkits.
- **A5:** platform compliance and certification work.

## Scope statement

A shared engine architecture and gameplay layer is realistic. A single identical renderer binary/source path across PC, Xbox
and PS5 is not a safe assumption. Backend-specific code, memory/residency policy, IO, input, packaging and certification
work will be required. Until SDK access and devkit test evidence exist, the platforms must be listed as **planned—not supported**.

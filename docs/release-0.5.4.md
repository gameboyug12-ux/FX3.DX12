# FX3/XWe 0.5.4 — CoreCLR and Bullet

Release branch: `release/0.5.4`

## C# scripting
This branch carries the experimental Microsoft .NET 10 CoreCLR host adapter from
`feature/xwe-csharp-runtime`. It hosts the installed CLR; it is not a custom CLR
implementation. Roslyn compilation, hot reload, managed entity/component bindings,
script lifecycle integration and sandboxing are not yet implemented.

Requirements: Windows x64, CMake 3.24+, Visual Studio C++ tools, .NET 10 SDK/runtime,
DXC and network access on first configure if Bullet is enabled.

## Bullet Physics
The new `xwe_physics_bullet` static module uses Bullet 3.25 through CMake FetchContent.
It provides a simple C++ wrapper for box/sphere rigid bodies, gravity, fixed-step
simulation, transform retrieval and central impulses. It is a CPU rigid-body backend;
the existing DX12 compute physics remains separate. Bullet is third-party and subject
to its upstream license.

## Build
```bat
cmake -S . -B build -A x64 -DDXC_EXECUTABLE="C:/XWe0.2/cmp-utils/dx/bin/x64/dxc.exe" -DXWE_BUILD_CSHARP_RUNTIME=ON -DXWE_ENABLE_BULLET=ON
cmake --build build --config Release
```

Set `-DXWE_ENABLE_BULLET=OFF` to skip dependency fetching.

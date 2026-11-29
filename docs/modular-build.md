# Modular XWe build (0.4.4)

The native build is split into two functional DLLs:

- xwe_dx.dll: engine loop, renderer, DX12/DXR implementation and native rendering support.
- xwe_core.dll: stable C ABI facade (XWeCreateApplication, XWeRunApplication, XWeDestroyApplication, XWeGetVersion).
- xwe_engine.dll: compatibility copy of xwe_core.dll for existing Python scripts.
- xwe_cs.dll: managed C# API assembly, built when the .NET SDK is installed.

Important: xwe_cs.dll is only the managed API contract assembly. This change does not embed Mono, implement a CLR host, or connect C# callbacks to native engine objects. Those are separate runtime integration tasks. No empty placeholder DLLs are created for subsystems without implementations.

## Build (Visual Studio x64)

```powershell
cmake -S . -B build -A x64 `
  -DXWE_BUILD_ENGINE=ON `
  -DXWE_BUILD_CSHARP=ON `
  -DFX3_BUILD_RENDERER=OFF `
  -DXC_EXECUTABLE="C:/XWe0.2/cmp-utils/dx/bin/x64/dxc.exe"

cmake --build build --config Release
```

Expected native outputs:
- build/bin/Release/xwe_core.dll
- build/bin/Release/xwe_dx.dll
- build/bin/Release/xwe_engine.dll (legacy compatibility copy)

When dotnet is installed:
- build/bin/Release/xwe_cs.dll

All four graphics shaders used by the current renderer plus the DXR pathtrace library are compiled into build/bin/Release/shaders.

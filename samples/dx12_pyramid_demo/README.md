# DX12 3D Pyramid + Ground + Orbit Camera

Standalone Win32/D3D12 sample. Draws a colored 3D pyramid and green ground quad with a continuously orbiting perspective camera.

Build with Visual Studio 2022 x64:
```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target xwe_dx12_pyramid_demo
.\build\demo\xwe_dx12_pyramid_demo.exe
```

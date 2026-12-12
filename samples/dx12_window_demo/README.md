# FX3 DX12 window demo

Minimal standalone Win32 + Direct3D 12 proof-of-life executable: creates a native window, device, direct queue, flip-model swapchain, RTVs, command allocators/list and fence; its message-driven main loop clears the backbuffer, transitions PRESENT/RENDER_TARGET, submits and presents.

Build from Visual Studio 2022 x64 Developer PowerShell:

```powershell
cmake -S . -B build -A x64 -DXWE_BUILD_DX12_WINDOW_DEMO=ON
cmake --build build --config Release --target xwe_dx12_window_demo
.\build\demo\xwe_dx12_window_demo.exe
```

Windows 10/11 and D3D12-capable graphics driver required. This sample clears the swapchain; it is not yet a scene renderer.

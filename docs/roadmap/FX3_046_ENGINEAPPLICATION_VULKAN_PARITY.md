# FX3.DX12 0.4.6 — EngineApplication and Vulkan renderer parity

## Release intent

0.4.6 is the renderer/runtime architecture milestone. Vulkan is intended to become a real
interactive renderer that can be selected in place of DX12, not merely a device bootstrap.
Parity means equivalent baseline scene rendering and lifecycle behavior; it does not mean
Vulkan immediately reproduces every optional DX12 capability (DXR, mesh shaders, sampler
feedback, vendor frame generation).

## Runtime ownership

- `EngineApplication` is the owning runtime object.
- `EngineApplication::Run()` is the standalone blocking message/render loop.
- Embedded editor mode uses explicit `Initialize(HWND)`, `Update(deltaTime)`,
  `Render()`, `Resize(width,height)`, `Stop()`, and `Shutdown()` calls. It must not
  block the Qt UI thread with the standalone Run loop.
- A narrow, versioned C ABI bridges PySide6 to the C++ object. It is an adapter, not
  the runtime's internal architecture.
- Keep declarations, ownership, errors, and lifecycle explicit. Avoid compressed
  multi-statement lines and hidden global state.

## Vulkan baseline for parity

1. Win32 surface and swapchain creation, present-mode selection, surface-format selection,
   resize/out-of-date handling, and clean teardown.
2. Physical-device selection based on required graphics and presentation queues and
   swapchain support; report selected GPU and capability gaps.
3. Per-frame command buffers, fences, semaphores, frame-index tracking, and robust
   synchronization without device-wide idle in the normal frame path.
4. Depth attachment, render pass or dynamic rendering path, graphics pipeline, shader
   loading, vertex/index buffers, descriptor management, and a baseline lit/textured mesh.
5. Camera and scene data path shared at the engine-facing abstraction level with DX12.
6. Validation-layer support in Debug, actionable error reporting, and resource lifetime
   diagnostics.
7. Shared renderer lifecycle contract: initialize, resize, render, wait-idle for teardown,
   and shutdown.
8. Backend-selection/configuration and graceful fallback only when explicitly permitted.
9. Automated or documented smoke validation on Windows for both DX12 and Vulkan.

## Parity boundaries

- Vulkan baseline must display the same sample scene and support editor-hosted HWND rendering
  and standalone windows before calling it DX12 baseline parity.
- DXR-specific effects require Vulkan ray-tracing extensions and separate capability checks;
  they are not silently emulated.
- AMD FSR Frame Generation integration is a distinct feature and must not be represented as
  available merely because Vulkan swapchain rendering works.
- GPU physics is separate from renderer parity.

## Code quality

- Prefer one operation per line and descriptive names.
- Keep functions focused and use RAII for Vulkan handles.
- No placeholder DLLs, empty backend implementations, or claims of successful builds without
  actual Windows/MSVC and Vulkan SDK validation.
- Update release notes with implemented versus deferred features and test evidence.

# XWe Renderer Resource API

The application chooses a renderer backend through a JSON config file and creates one opaque resource context via the stable C ABI in `XWe/Resource.h`.

## Config

```json
{
  "application": "My Game",
  "backend": "vulkan",
  "backend_module": "../engine/xwevk.dll",
  "adapter": "high-performance",
  "validation": false,
  "allow_fallback": true,
  "max_frames_in_flight": 2
}
```

- `backend_module` is required. It may be absolute or relative to the config file directory.
- `backend` is checked against the loaded plugin identity (vulkan, webgpu, d3d12/dx12, d3d11/dx11).
- Adapter preferences currently implemented by Vulkan: `default`, `high-performance`/`discrete`, `low-power`/`integrated`, and `cpu`. If the requested class is unavailable, selection falls back to another graphics-capable adapter.
- `application` supplies the Vulkan application name and backend create descriptor.
- `validation`, `allow_fallback`, and `max_frames_in_flight` are transported in the ABI descriptor/config; backend validation toggles and frame scheduling are not yet implemented by all plugins.
- The caller must destroy the resource context before unloading the renderer or backend module.

## C ABI usage

```cpp
XWeResourceCreateInfo ci{};
ci.struct_size = sizeof(ci);
ci.utf8_config_path = "config/renderer.json";
char error[512]{};
XWeResourceContext* renderer = XWeResourceCreate(&ci, error, sizeof(error));
if (!renderer) { /* log error */ }
const XWeRenderBackendInfo* gpu = XWeResourceGetDeviceInfo(renderer);
// ... use backend-specific API while context is alive ...
XWeResourceDestroy(renderer);
```

Build the sample with `-DXWE_BUILD_RESOURCE_SAMPLE=ON`.

#include "XWe/WebGPUBackend.h"
#include <webgpu/webgpu.h>

#include <cstring>
#include <new>

namespace {
struct WebGPUDeviceState {
    WGPUInstance instance = nullptr;
    WGPUAdapter adapter = nullptr;
    WGPUDevice device = nullptr;
};

void SetError(char* dst, uint32_t cap, const char* msg) {
    if (!dst || cap == 0) return;
    std::strncpy(dst, msg, cap - 1);
    dst[cap - 1] = '\\0';
}
void Destroy(WebGPUDeviceState* s) {
    if (!s) return;
    if (s->device) wgpuDeviceRelease(s->device);
    if (s->adapter) wgpuAdapterRelease(s->adapter);
    if (s->instance) wgpuInstanceRelease(s->instance);
    delete s;
}
}

/* wgpu-native/Dawn legacy callback ABI. SDKs that expose the newer
   asynchronous callback-info API should provide a compatibility shim. */
extern "C" XWE_WEBGPU_API XWeWebGPUDeviceHandle
XWeWebGPUCreateDevice(const XWeRenderDeviceCreateDesc* create_info, XWeRenderBackendInfo* out_info, char* error_text,
                      uint32_t error_capacity) {
    if (!out_info || out_info->struct_size < sizeof(XWeRenderBackendInfo)) {
        SetError(error_text, error_capacity, "out_info is null or has invalid struct_size");
        return nullptr;
    }
    auto* s = new (std::nothrow) WebGPUDeviceState{};
    if (!s) { SetError(error_text, error_capacity, "Out of memory"); return nullptr; }

    s->instance = wgpuCreateInstance(nullptr);
    if (!s->instance) { SetError(error_text, error_capacity, "wgpuCreateInstance failed"); Destroy(s); return nullptr; }

    WGPURequestAdapterOptions adapter_options{};
    WGPUAdapter adapter = nullptr;
    wgpuInstanceRequestAdapter(s->instance, &adapter_options,
        [](WGPURequestAdapterStatus status, WGPUAdapter result, const char*, void* userdata) {
            if (status == WGPURequestAdapterStatus_Success) *static_cast<WGPUAdapter*>(userdata) = result;
        }, &adapter);
    if (!adapter) { SetError(error_text, error_capacity, "No WebGPU adapter returned (callback API may require event pumping)"); Destroy(s); return nullptr; }
    s->adapter = adapter;

    WGPUDeviceDescriptor device_desc{};
    WGPUDevice device = nullptr;
    wgpuAdapterRequestDevice(s->adapter, &device_desc,
        [](WGPURequestDeviceStatus status, WGPUDevice result, const char*, void* userdata) {
            if (status == WGPURequestDeviceStatus_Success) *static_cast<WGPUDevice*>(userdata) = result;
        }, &device);
    if (!device) { SetError(error_text, error_capacity, "WebGPU device request failed"); Destroy(s); return nullptr; }
    s->device = device;

    WGPUAdapterProperties props{};
    wgpuAdapterGetProperties(s->adapter, &props);
    XWeRenderBackendInfo info{};
    info.struct_size = sizeof(info);
    info.backend = XWE_RENDER_BACKEND_WEBGPU;
    info.api_major = 1;
    info.api_minor = 0;
    if (props.name) std::strncpy(info.device_name, props.name, sizeof(info.device_name) - 1);
    *out_info = info;
    if (error_text && error_capacity) error_text[0] = '\\0';
    return s;
}
extern "C" XWE_WEBGPU_API void XWeWebGPUDestroyDevice(XWeWebGPUDeviceHandle h) {
    Destroy(static_cast<WebGPUDeviceState*>(h));
}
extern "C" XWE_WEBGPU_API const XWeRenderBackendApi* XWeGetRenderBackendApi(void) {
    static const XWeRenderBackendApi api{sizeof(XWeRenderBackendApi), XWE_RENDER_BACKEND_WEBGPU,
        reinterpret_cast<XWeRenderCreateDeviceFn>(&XWeWebGPUCreateDevice),
        reinterpret_cast<XWeRenderDestroyDeviceFn>(&XWeWebGPUDestroyDevice)};
    return &api;
}

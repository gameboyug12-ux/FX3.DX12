#include "XWe/Game/RendererABI.h"
#include "XWe/HAL.h"

#include <cstring>
#include <new>

struct XWeGameRenderer {
    XWeRenderBackendApi backend_api{};
    void* backend_module = nullptr;
    void* native_device = nullptr;
    XWeRenderBackendInfo device_info{};
};

namespace {
void SetError(char* dst, uint32_t cap, const char* message) {
    if (!dst || cap == 0) return;
    std::strncpy(dst, message, cap - 1);
    dst[cap - 1] = '\0';
}
bool IsSupported(XWeRenderBackendKind kind) {
    return kind == XWE_RENDER_BACKEND_D3D12 ||
           kind == XWE_RENDER_BACKEND_D3D11 ||
           kind == XWE_RENDER_BACKEND_VULKAN ||
           kind == XWE_RENDER_BACKEND_WEBGPU;
}
}

extern "C" uint32_t XWeGameRendererGetAbiVersion(void) {
    return XWE_GAME_RENDERER_ABI_VERSION;
}

extern "C" XWeGameRenderer* XWeGameRendererCreate(
    const XWeGameRendererCreateInfo* ci, char* error_text, uint32_t error_capacity) {
    if (!ci || ci->struct_size < sizeof(XWeGameRendererCreateInfo) ||
        !ci->backend_module_path || !ci->backend_module_path[0] ||
        !IsSupported(ci->backend)) {
        SetError(error_text, error_capacity, "Invalid renderer create info or unsupported backend");
        return nullptr;
    }

    auto* renderer = new (std::nothrow) XWeGameRenderer{};
    if (!renderer) {
        SetError(error_text, error_capacity, "Out of memory allocating renderer facade");
        return nullptr;
    }

    renderer->backend_api.struct_size = sizeof(XWeRenderBackendApi);
    if (!XWeRenderLoadBackend(ci->backend_module_path,
                              &renderer->backend_api,
                              &renderer->backend_module)) {
        SetError(error_text, error_capacity, "Could not load backend module or its XWe renderer ABI");
        delete renderer;
        return nullptr;
    }
    if (renderer->backend_api.backend != ci->backend) {
        SetError(error_text, error_capacity, "Loaded backend kind does not match requested backend");
        XWeRenderUnloadBackend(renderer->backend_module);
        delete renderer;
        return nullptr;
    }

    renderer->device_info.struct_size = sizeof(XWeRenderBackendInfo);
    char backend_error[512]{};
    renderer->native_device = renderer->backend_api.create_device(
        ci->device_desc, &renderer->device_info, backend_error, sizeof(backend_error));
    if (!renderer->native_device ||
        !XWeRenderValidateBackendInfo(&renderer->device_info) ||
        renderer->device_info.backend != ci->backend) {
        SetError(error_text, error_capacity,
                 backend_error[0] ? backend_error : "Backend failed to create a valid device");
        if (renderer->native_device)
            renderer->backend_api.destroy_device(renderer->native_device);
        XWeRenderUnloadBackend(renderer->backend_module);
        delete renderer;
        return nullptr;
    }

    if (error_text && error_capacity) error_text[0] = '\0';
    return renderer;
}

extern "C" void XWeGameRendererDestroy(XWeGameRenderer* renderer) {
    if (!renderer) return;
    if (renderer->native_device && renderer->backend_api.destroy_device)
        renderer->backend_api.destroy_device(renderer->native_device);
    renderer->native_device = nullptr;
    if (renderer->backend_module)
        XWeRenderUnloadBackend(renderer->backend_module);
    renderer->backend_module = nullptr;
    delete renderer;
}

extern "C" int32_t XWeGameRendererGetInfo(
    const XWeGameRenderer* renderer, XWeGameRendererInfo* out_info) {
    if (!renderer || !out_info || out_info->struct_size < sizeof(XWeGameRendererInfo))
        return 0;
    XWeGameRendererInfo info{};
    info.struct_size = sizeof(info);
    info.abi_version = XWE_GAME_RENDERER_ABI_VERSION;
    info.backend = renderer->backend_api.backend;
    info.device = renderer->device_info;
    *out_info = info;
    return 1;
}

extern "C" void* XWeGameRendererGetNativeDevice(XWeGameRenderer* renderer) {
    return renderer ? renderer->native_device : nullptr;
}

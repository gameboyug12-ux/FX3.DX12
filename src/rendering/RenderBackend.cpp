#include "XWe/RenderBackend.h"
#include <Windows.h>

extern "C" XWE_RENDER_API uint32_t XWeRenderGetAbiVersion(void) {
    return 1;
}

extern "C" XWE_RENDER_API int32_t
XWeRenderValidateBackendInfo(const XWeRenderBackendInfo* info) {
    if (info == nullptr || info->struct_size < sizeof(XWeRenderBackendInfo)) return 0;
    return info->backend == XWE_RENDER_BACKEND_D3D12 ||
           info->backend == XWE_RENDER_BACKEND_VULKAN ||
           info->backend == XWE_RENDER_BACKEND_WEBGPU;
}

extern "C" XWE_RENDER_API int32_t
XWeRenderLoadBackend(const wchar_t* dll_path, XWeRenderBackendApi* out_api, void** out_module) {
    if (dll_path == nullptr || out_api == nullptr || out_module == nullptr ||
        out_api->struct_size < sizeof(XWeRenderBackendApi)) return 0;

    HMODULE module = LoadLibraryW(dll_path);
    if (module == nullptr) return 0;

    using GetApiFn = const XWeRenderBackendApi* (*)();
    auto get_api = reinterpret_cast<GetApiFn>(GetProcAddress(module, "XWeGetRenderBackendApi"));
    const XWeRenderBackendApi* api = get_api ? get_api() : nullptr;
    if (api == nullptr || api->struct_size < sizeof(XWeRenderBackendApi) ||
        api->create_device == nullptr || api->destroy_device == nullptr ||
        (api->backend != XWE_RENDER_BACKEND_D3D12 &&
         api->backend != XWE_RENDER_BACKEND_VULKAN &&
         api->backend != XWE_RENDER_BACKEND_WEBGPU)) {
        FreeLibrary(module);
        return 0;
    }

    *out_api = *api;
    *out_module = module;
    return 1;
}

extern "C" XWE_RENDER_API void XWeRenderUnloadBackend(void* module) {
    if (module != nullptr) FreeLibrary(static_cast<HMODULE>(module));
}

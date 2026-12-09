#include "XWe/RenderBackend.h"
#include <dlfcn.h>
#include <cstdlib>
#include <cwchar>

extern "C" XWE_RENDER_API uint32_t XWeRenderGetAbiVersion(void) { return 1; }

extern "C" XWE_RENDER_API int32_t
XWeRenderValidateBackendInfo(const XWeRenderBackendInfo* info) {
    if (!info || info->struct_size < sizeof(XWeRenderBackendInfo)) return 0;
    return info->backend == XWE_RENDER_BACKEND_VULKAN ||
           info->backend == XWE_RENDER_BACKEND_WEBGPU;
}

extern "C" XWE_RENDER_API int32_t
XWeRenderLoadBackend(const wchar_t* dll_path, XWeRenderBackendApi* out_api, void** out_module) {
    if (!dll_path || !out_api || !out_module || out_api->struct_size < sizeof(XWeRenderBackendApi)) return 0;
    char path[2048]{};
    const size_t converted = std::wcstombs(path, dll_path, sizeof(path)-1);
    if (converted == static_cast<size_t>(-1)) return 0;
    void* module = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!module) return 0;
    using GetApiFn = const XWeRenderBackendApi* (*)();
    auto get_api = reinterpret_cast<GetApiFn>(dlsym(module, "XWeGetRenderBackendApi"));
    const XWeRenderBackendApi* api = get_api ? get_api() : nullptr;
    if (!api || api->struct_size < sizeof(XWeRenderBackendApi) ||
        !api->create_device || !api->destroy_device ||
        (api->backend != XWE_RENDER_BACKEND_VULKAN && api->backend != XWE_RENDER_BACKEND_WEBGPU)) {
        dlclose(module); return 0;
    }
    *out_api = *api; *out_module = module; return 1;
}
extern "C" XWE_RENDER_API void XWeRenderUnloadBackend(void* module) { if (module) dlclose(module); }

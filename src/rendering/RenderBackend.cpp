#include "XWe/RenderBackend.h"
#include "XWe/HAL.h"
#include <Windows.h>

extern "C" XWE_RENDER_API uint32_t XWeRenderGetAbiVersion(void) { return 1; }
extern "C" XWE_RENDER_API int32_t XWeRenderValidateBackendInfo(const XWeRenderBackendInfo* info) {
    if (!info || info->struct_size < sizeof(XWeRenderBackendInfo)) return 0;
    return info->backend == XWE_RENDER_BACKEND_D3D12 || info->backend == XWE_RENDER_BACKEND_D3D11 || info->backend == XWE_RENDER_BACKEND_VULKAN || info->backend == XWE_RENDER_BACKEND_WEBGPU;
}
extern "C" XWE_RENDER_API int32_t XWeRenderLoadBackend(const wchar_t* path, XWeRenderBackendApi* out, void** module) {
    if (!path || !out || !module || out->struct_size < sizeof(XWeRenderBackendApi)) return 0;
    int bytes=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,path,-1,nullptr,0,nullptr,nullptr);
    if(bytes<=0)return 0; char utf8[4096]{}; if(bytes>(int)sizeof(utf8)||!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,path,-1,utf8,bytes,nullptr,nullptr))return 0;
    void* m=XWeHALLoadModule(utf8); if(!m)return 0;
    using GetApiFn=const XWeRenderBackendApi*(*)(); auto get=reinterpret_cast<GetApiFn>(XWeHALGetSymbol(m,"XWeGetRenderBackendApi")); const auto* api=get?get():nullptr;
    if(!api||api->struct_size<sizeof(XWeRenderBackendApi)||!api->create_device||!api->destroy_device||
       (api->backend!=XWE_RENDER_BACKEND_D3D12&&api->backend!=XWE_RENDER_BACKEND_D3D11&&api->backend!=XWE_RENDER_BACKEND_VULKAN&&api->backend!=XWE_RENDER_BACKEND_WEBGPU)){XWeHALUnloadModule(m);return 0;}
    *out=*api;*module=m;return 1;
}
extern "C" XWE_RENDER_API void XWeRenderUnloadBackend(void* module){XWeHALUnloadModule(module);}

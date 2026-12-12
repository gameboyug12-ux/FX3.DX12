#include "XWe/RenderBackend.h"
#include "XWe/HAL.h"
extern "C" XWE_RENDER_API uint32_t XWeRenderGetAbiVersion(void){return 1;}
extern "C" XWE_RENDER_API int32_t XWeRenderValidateBackendInfo(const XWeRenderBackendInfo* i){if(!i||i->struct_size<sizeof(*i))return 0;return i->backend==XWE_RENDER_BACKEND_D3D12||i->backend==XWE_RENDER_BACKEND_D3D11||i->backend==XWE_RENDER_BACKEND_VULKAN||i->backend==XWE_RENDER_BACKEND_WEBGPU;}
extern "C" XWE_RENDER_API int32_t XWeRenderLoadBackend(const char* path,XWeRenderBackendApi* out,void** module){
 if(!path||!out||!module||out->struct_size<sizeof(*out))return 0;void*m=XWeHALLoadModule(path);if(!m)return 0;
 using GetApi=const XWeRenderBackendApi*(*)();auto fn=reinterpret_cast<GetApi>(XWeHALGetSymbol(m,"XWeGetRenderBackendApi"));const auto*a=fn?fn():nullptr;
 if(!a||a->struct_size<sizeof(*a)||!a->create_device||!a->destroy_device||(a->backend!=XWE_RENDER_BACKEND_D3D12&&a->backend!=XWE_RENDER_BACKEND_D3D11&&a->backend!=XWE_RENDER_BACKEND_VULKAN&&a->backend!=XWE_RENDER_BACKEND_WEBGPU)){XWeHALUnloadModule(m);return 0;}*out=*a;*module=m;return 1;
}
extern "C" XWE_RENDER_API void XWeRenderUnloadBackend(void*m){XWeHALUnloadModule(m);}

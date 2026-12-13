#include "XWe/RenderBackend.h"
#include "XWe/GDKPlatform.h"
#include <d3d12.h>
#include <new>
#include <cstring>
#include <cstdio>
namespace {
struct GdkD3D12State { ID3D12Device* device=nullptr; };
void destroy(GdkD3D12State* s) noexcept { if(s){ if(s->device)s->device->Release(); delete s; } }
void error(char* out,uint32_t cap,const char* msg) noexcept { if(out&&cap){std::strncpy(out,msg,cap-1);out[cap-1]='\0';} }
}
extern "C" XWE_RENDER_API void* XWeGDKDX12CreateDevice(
 const XWeRenderDeviceCreateDesc* desc,XWeRenderBackendInfo* out,char* err,uint32_t cap) {
 if(!out||out->struct_size<sizeof(*out)){error(err,cap,"invalid backend info buffer");return nullptr;}
 if(!XWeGDKPlatformInitialize()){error(err,cap,"GDK runtime/platform initialization failed");return nullptr;}
 auto* s=new(std::nothrow) GdkD3D12State{}; if(!s){error(err,cap,"out of memory");return nullptr;}
 // Xbox selects the platform's default D3D12 adapter; do not enumerate desktop DXGI adapters.
 HRESULT hr=D3D12CreateDevice(nullptr,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&s->device));
 if(FAILED(hr)){error(err,cap,"GDK D3D12 device creation failed");destroy(s);return nullptr;}
 XWeRenderBackendInfo info{};info.struct_size=sizeof(info);info.backend=XWE_RENDER_BACKEND_D3D12;info.api_major=12;info.api_minor=0;
 #if defined(_GAMING_XBOX_SCARLETT)
 std::strncpy(info.device_name,"Xbox Series X|S D3D12",sizeof(info.device_name)-1);
 #elif defined(_GAMING_XBOX)
 std::strncpy(info.device_name,"Xbox D3D12",sizeof(info.device_name)-1);
 #else
 std::strncpy(info.device_name,"GDK D3D12 (target not identified)",sizeof(info.device_name)-1);
 #endif
 *out=info;if(err&&cap)err[0]='\0';(void)desc;return s;
}
extern "C" XWE_RENDER_API void XWeGDKDX12DestroyDevice(void* p){destroy(static_cast<GdkD3D12State*>(p));}
extern "C" XWE_RENDER_API const XWeRenderBackendApi* XWeGetRenderBackendApi(void){
 static const XWeRenderBackendApi api{sizeof(api),XWE_RENDER_BACKEND_D3D12,&XWeGDKDX12CreateDevice,&XWeGDKDX12DestroyDevice};return &api;
}

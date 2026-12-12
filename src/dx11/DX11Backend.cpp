#include "XWe/RenderBackend.h"
#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <new>
#include <cstring>
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"dxgi.lib")
namespace { struct State { ID3D11Device* device=nullptr; ID3D11DeviceContext* context=nullptr; };
void copyName(char* dst,size_t cap,const wchar_t* src){ if(!cap)return; int n=WideCharToMultiByte(CP_UTF8,0,src,-1,dst,(int)cap,nullptr,nullptr); if(n<=0)dst[0]=0;dst[cap-1]=0; }
void destroy(State* s){if(!s)return;if(s->context)s->context->Release();if(s->device)s->device->Release();delete s;}
}
extern "C" XWE_RENDER_API void* XWeDX11CreateDevice(const XWeRenderDeviceCreateDesc* create_info,XWeRenderBackendInfo* out,char* err,uint32_t cap){
 if(!out||out->struct_size<sizeof(*out)){if(err&&cap)std::strncpy(err,"invalid backend info",cap-1);return nullptr;}
 auto*s=new(std::nothrow)State{};if(!s)return nullptr;D3D_FEATURE_LEVEL level{};
 HRESULT hr=D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&s->device,&level,&s->context);
 if(FAILED(hr)){hr=D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&s->device,&level,&s->context);}
 if(FAILED(hr)){if(err&&cap){std::strncpy(err,"D3D11 device creation failed",cap-1);err[cap-1]=0;}destroy(s);return nullptr;}
 XWeRenderBackendInfo info{};info.struct_size=sizeof(info);info.backend=XWE_RENDER_BACKEND_D3D11;info.api_major=11;info.api_minor=0;
 IDXGIDevice* dxgi=nullptr;IDXGIAdapter* adapter=nullptr;DXGI_ADAPTER_DESC desc{};
 if(SUCCEEDED(s->device->QueryInterface(__uuidof(IDXGIDevice),(void**)&dxgi))&&dxgi){if(SUCCEEDED(dxgi->GetAdapter(&adapter))&&adapter){adapter->GetDesc(&desc);copyName(info.device_name,sizeof(info.device_name),desc.Description);adapter->Release();}dxgi->Release();}
 *out=info;if(err&&cap)err[0]=0;return s;
}
extern "C" XWE_RENDER_API void XWeDX11DestroyDevice(void*p){destroy(static_cast<State*>(p));}
extern "C" XWE_RENDER_API const XWeRenderBackendApi* XWeGetRenderBackendApi(void){static const XWeRenderBackendApi api{sizeof(api),XWE_RENDER_BACKEND_D3D11,&XWeDX11CreateDevice,&XWeDX11DestroyDevice};return &api;}

#include "XWe/RenderBackend.h"
#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <new>
#include <cstring>
#pragma comment(lib,"d3d12.lib")
#pragma comment(lib,"dxgi.lib")
namespace { struct State { ID3D12Device* device=nullptr; };
void copyName(char* dst,size_t cap,const wchar_t* src){if(!cap)return;int n=WideCharToMultiByte(CP_UTF8,0,src,-1,dst,(int)cap,nullptr,nullptr);if(n<=0)dst[0]=0;dst[cap-1]=0;}
void destroy(State*s){if(s){if(s->device)s->device->Release();delete s;}}
}
extern "C" XWE_RENDER_API void* XWeDX12CreateDevice(const XWeRenderDeviceCreateDesc* create_info,XWeRenderBackendInfo*out,char*err,uint32_t cap){
 if(!out||out->struct_size<sizeof(*out)){if(err&&cap)std::strncpy(err,"invalid backend info",cap-1);return nullptr;}
 auto*s=new(std::nothrow)State{};if(!s)return nullptr;IDXGIFactory6*f=nullptr;HRESULT hr=CreateDXGIFactory2(0,IID_PPV_ARGS(&f));
 if(SUCCEEDED(hr)&&f){for(UINT i=0;;++i){IDXGIAdapter1*a=nullptr;if(f->EnumAdapters1(i,&a)==DXGI_ERROR_NOT_FOUND)break;if(!a)continue;DXGI_ADAPTER_DESC1 d{};a->GetDesc1(&d);if(!(d.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)&&SUCCEEDED(D3D12CreateDevice(a,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&s->device)))){a->Release();break;}a->Release();}}
 if(!s->device)hr=D3D12CreateDevice(nullptr,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&s->device));else hr=S_OK;
 if(f)f->Release();if(FAILED(hr)||!s->device){if(err&&cap){std::strncpy(err,"D3D12 device creation failed",cap-1);err[cap-1]=0;}destroy(s);return nullptr;}
 XWeRenderBackendInfo info{};info.struct_size=sizeof(info);info.backend=XWE_RENDER_BACKEND_D3D12;info.api_major=12;info.api_minor=0;
 IDXGIDevice* dxgi=nullptr;IDXGIAdapter* a=nullptr;DXGI_ADAPTER_DESC d{};if(SUCCEEDED(s->device->QueryInterface(__uuidof(IDXGIDevice),(void**)&dxgi))&&dxgi){if(SUCCEEDED(dxgi->GetAdapter(&a))&&a){a->GetDesc(&d);copyName(info.device_name,sizeof(info.device_name),d.Description);a->Release();}dxgi->Release();}
 *out=info;if(err&&cap)err[0]=0;return s;
}
extern "C" XWE_RENDER_API void XWeDX12DestroyDevice(void*p){destroy(static_cast<State*>(p));}
extern "C" XWE_RENDER_API const XWeRenderBackendApi* XWeGetRenderBackendApi(void){static const XWeRenderBackendApi api{sizeof(api),XWE_RENDER_BACKEND_D3D12,&XWeDX12CreateDevice,&XWeDX12DestroyDevice};return &api;}

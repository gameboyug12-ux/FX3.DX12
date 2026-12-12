#include "XWe/DX/DX11/DX11Raytracing.hpp"
#if defined(_WIN32)
#include <d3dcompiler.h>
#include <cstring>
#include <limits>
#pragma comment(lib,"d3dcompiler.lib")

namespace XWe::DX::DX11 {
namespace {
struct Constants {
    float origin[3]; float fov;
    float forward[3]; float aspect;
    float right[3]; float pad0;
    float up[3]; float pad1;
    uint32_t width,height,triangle_count,pad2;
};
const char* kCS=R"(
struct Tri { float3 a; float3 b; float3 c; };
StructuredBuffer<Tri> tris : register(t0);
RWTexture2D<float4> target : register(u0);
cbuffer Camera : register(b0) {
 float3 origin; float fov;
 float3 forward; float aspect;
 float3 right; float pad0;
 float3 up; float pad1;
 uint width; uint height; uint triangle_count; uint pad2;
};
[numthreads(8,8,1)]
void CSMain(uint3 id:SV_DispatchThreadID) {
 if(id.x>=width || id.y>=height) return;
 float2 uv=((float2(id.xy)+0.5)/float2(width,height))*2.0-1.0;
 uv.y=-uv.y;
 float scale=tan(fov*0.5);
 float3 rd=normalize(forward+right*(uv.x*aspect*scale)+up*(uv.y*scale));
 float closest=1e30; float3 hitN=float3(0,0,0); bool hit=false;
 [loop] for(uint i=0;i<triangle_count;i++) {
   Tri t=tris[i]; float3 e1=t.b-t.a, e2=t.c-t.a;
   float3 p=cross(rd,e2); float det=dot(e1,p);
   if(abs(det)<1e-7) continue;
   float inv=1.0/det; float3 s=origin-t.a;
   float u=dot(s,p)*inv; if(u<0||u>1) continue;
   float3 q=cross(s,e1); float v=dot(rd,q)*inv;
   if(v<0||u+v>1) continue;
   float dist=dot(e2,q)*inv;
   if(dist>0.001 && dist<closest) { closest=dist; hitN=normalize(cross(e1,e2)); hit=true; }
 }
 if(hit) { float light=0.18+0.82*saturate(dot(abs(hitN),normalize(float3(-0.4,0.8,-0.3))));
            target[id.xy]=float4(float3(0.25,0.65,0.95)*light,1); }
 else { float t=saturate(rd.y*0.5+0.5); target[id.xy]=float4(lerp(float3(0.025,0.035,0.06),float3(0.35,0.52,0.75),t),1); }
}
)";
}
HRESULT DX11Raytracing::Initialize(ID3D11Device* device) noexcept {
 if(!device) return E_INVALIDARG; Shutdown(); device_=device;
 Microsoft::WRL::ComPtr<ID3DBlob> bytecode,errors;
 HRESULT hr=D3DCompile(kCS,std::strlen(kCS),"XWeDX11SoftwareRT",nullptr,nullptr,"CSMain","cs_5_0",
                       D3DCOMPILE_ENABLE_STRICTNESS,0,&bytecode,&errors);
 if(FAILED(hr)) { device_.Reset(); return hr; }
 hr=device_->CreateComputeShader(bytecode->GetBufferPointer(),bytecode->GetBufferSize(),nullptr,&shader_);
 if(FAILED(hr)) device_.Reset();
 return hr;
}
HRESULT DX11Raytracing::SetTriangles(const RTTriangle* tris,uint32_t count) noexcept {
 if(!device_ || (count && !tris)) return E_INVALIDARG;
 triangle_srv_.Reset(); triangle_buffer_.Reset(); triangle_count_=0;
 if(!count) return S_OK;
 if(count>UINT_MAX/sizeof(RTTriangle)) return E_INVALIDARG;
 D3D11_BUFFER_DESC bd{}; bd.ByteWidth=count*sizeof(RTTriangle); bd.Usage=D3D11_USAGE_DEFAULT;
 bd.BindFlags=D3D11_BIND_SHADER_RESOURCE; bd.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
 bd.StructureByteStride=sizeof(RTTriangle);
 D3D11_SUBRESOURCE_DATA init{}; init.pSysMem=tris;
 HRESULT hr=device_->CreateBuffer(&bd,&init,&triangle_buffer_); if(FAILED(hr)) return hr;
 D3D11_SHADER_RESOURCE_VIEW_DESC sd{}; sd.Format=DXGI_FORMAT_UNKNOWN;
 sd.ViewDimension=D3D11_SRV_DIMENSION_BUFFER; sd.Buffer.NumElements=count;
 hr=device_->CreateShaderResourceView(triangle_buffer_.Get(),&sd,&triangle_srv_);
 if(SUCCEEDED(hr)) triangle_count_=count; else triangle_buffer_.Reset();
 return hr;
}
HRESULT DX11Raytracing::CreateOutput(uint32_t w,uint32_t h) noexcept {
 if(!device_ || !w || !h) return E_INVALIDARG;
 output_srv_.Reset(); output_uav_.Reset(); output_.Reset();
 D3D11_TEXTURE2D_DESC td{}; td.Width=w; td.Height=h; td.MipLevels=1; td.ArraySize=1;
 td.Format=DXGI_FORMAT_R16G16B16A16_FLOAT; td.SampleDesc.Count=1; td.Usage=D3D11_USAGE_DEFAULT;
 td.BindFlags=D3D11_BIND_UNORDERED_ACCESS|D3D11_BIND_SHADER_RESOURCE;
 HRESULT hr=device_->CreateTexture2D(&td,nullptr,&output_); if(FAILED(hr)) return hr;
 hr=device_->CreateUnorderedAccessView(output_.Get(),nullptr,&output_uav_); if(FAILED(hr)) return hr;
 hr=device_->CreateShaderResourceView(output_.Get(),nullptr,&output_srv_);
 if(SUCCEEDED(hr)){width_=w;height_=h;} else {output_.Reset();output_uav_.Reset();}
 return hr;
}
HRESULT DX11Raytracing::Dispatch(ID3D11DeviceContext* ctx,const RTRayCamera& cam) noexcept {
 if(!ctx || !shader_ || !output_uav_ || !width_ || !height_) return E_UNEXPECTED;
 Constants c{}; std::memcpy(c.origin,cam.origin,sizeof(c.origin)); c.fov=cam.vertical_fov_radians;
 std::memcpy(c.forward,cam.forward,sizeof(c.forward)); c.aspect=float(width_)/float(height_);
 std::memcpy(c.right,cam.right,sizeof(c.right)); std::memcpy(c.up,cam.up,sizeof(c.up));
 c.width=width_; c.height=height_; c.triangle_count=triangle_count_;
 D3D11_BUFFER_DESC bd{}; bd.ByteWidth=sizeof(Constants); bd.Usage=D3D11_USAGE_DEFAULT;
 bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
 D3D11_SUBRESOURCE_DATA init{}; init.pSysMem=&c;
 Microsoft::WRL::ComPtr<ID3D11Buffer> cb; HRESULT hr=device_->CreateBuffer(&bd,&init,&cb);
 if(FAILED(hr)) return hr;
 ID3D11ShaderResourceView* srvs[]={triangle_srv_.Get()};
 ID3D11UnorderedAccessView* uavs[]={output_uav_.Get()};
 ID3D11Buffer* cbs[]={cb.Get()};
 ctx->CSSetShader(shader_.Get(),nullptr,0); ctx->CSSetConstantBuffers(0,1,cbs);
 ctx->CSSetShaderResources(0,1,srvs); ctx->CSSetUnorderedAccessViews(0,1,uavs,nullptr);
 ctx->Dispatch((width_+7)/8,(height_+7)/8,1);
 ID3D11ShaderResourceView* null_srv[]={nullptr}; ID3D11UnorderedAccessView* null_uav[]={nullptr};
 ctx->CSSetShaderResources(0,1,null_srv); ctx->CSSetUnorderedAccessViews(0,1,null_uav,nullptr);
 ctx->CSSetShader(nullptr,nullptr,0); return S_OK;
}
void DX11Raytracing::Shutdown() noexcept {
 triangle_srv_.Reset(); triangle_buffer_.Reset(); output_srv_.Reset(); output_uav_.Reset(); output_.Reset();
 shader_.Reset(); device_.Reset(); triangle_count_=width_=height_=0;
}
}
#endif

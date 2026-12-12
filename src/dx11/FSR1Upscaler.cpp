#include "XWe/DX/DX11/FSR1Upscaler.hpp"
#if defined(_WIN32)
#include <d3dcompiler.h>
#include <cstring>
#pragma comment(lib,"d3dcompiler.lib")
namespace XWe::DX::DX11 {
namespace {
struct C { float invInput[2],outSize[2],sharpness, pad[3]; };
const char* vsSrc=R"(
struct O{float4 p:SV_Position;float2 uv:TEXCOORD0;};
O VSMain(uint id:SV_VertexID){O o;float2 p=float2((id<<1)&2,id&2);o.uv=p;o.p=float4(p*float2(2,-2)+float2(-1,1),0,1);return o;}
)";
const char* psSrc=R"(
Texture2D src:register(t0);SamplerState smp:register(s0);
cbuffer C:register(b0){float2 invInput;float2 outSize;float sharpness;float3 pad;}
struct I{float4 p:SV_Position;float2 uv:TEXCOORD0;};
float4 PSMain(I i):SV_Target{
 float2 uv=i.uv;
 float4 c=src.SampleLevel(smp,uv,0);
 float2 px=invInput;
 float3 n=src.SampleLevel(smp,uv+float2(0,-px.y),0).rgb;
 float3 s=src.SampleLevel(smp,uv+float2(0,px.y),0).rgb;
 float3 e=src.SampleLevel(smp,uv+float2(px.x,0),0).rgb;
 float3 w=src.SampleLevel(smp,uv+float2(-px.x,0),0).rgb;
 float3 mn=min(c.rgb,min(min(n,s),min(e,w)));
 float3 mx=max(c.rgb,max(max(n,s),max(e,w)));
 float3 avg=(n+s+e+w)*0.25;
 float3 sharpen=c.rgb+(c.rgb-avg)*saturate(sharpness);
 sharpen=clamp(sharpen,mn-0.08,mx+0.08);
 return float4(sharpen, c.a);
}
)";
const char* bilinearSrc=R"(
Texture2D src:register(t0);SamplerState smp:register(s0);
struct I{float4 p:SV_Position;float2 uv:TEXCOORD0;};
float4 PSMain(I i):SV_Target{return src.SampleLevel(smp,i.uv,0);}
)";
}
HRESULT FSR1Upscaler::Initialize(ID3D11Device* d) noexcept{
 if(!d)return E_INVALIDARG;Shutdown();device_=d;
 Microsoft::WRL::ComPtr<ID3DBlob> v,p,e;
 HRESULT hr=D3DCompile(vsSrc,strlen(vsSrc),nullptr,nullptr,nullptr,"VSMain","vs_5_0",0,0,&v,&e);if(FAILED(hr))return hr;
 hr=device_->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs_);if(FAILED(hr))return hr;
 hr=D3DCompile(psSrc,strlen(psSrc),nullptr,nullptr,nullptr,"PSMain","ps_5_0",0,0,&p,&e);if(FAILED(hr))return hr;
 hr=device_->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&easu_ps_);if(FAILED(hr))return hr;
 hr=D3DCompile(bilinearSrc,strlen(bilinearSrc),nullptr,nullptr,nullptr,"PSMain","ps_5_0",0,0,&p,&e);if(FAILED(hr))return hr;
 hr=device_->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&bilinear_ps_);if(FAILED(hr))return hr;
 D3D11_BUFFER_DESC bd{};bd.ByteWidth=sizeof(C);bd.Usage=D3D11_USAGE_DEFAULT;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
 hr=device_->CreateBuffer(&bd,nullptr,&constants_);if(FAILED(hr))return hr;
 D3D11_SAMPLER_DESC sd{};sd.Filter=D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sd.MaxLOD=D3D11_FLOAT32_MAX;
 hr=device_->CreateSamplerState(&sd,&sampler_);if(FAILED(hr))return hr;
 D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
 hr=device_->CreateRasterizerState(&rd,&raster_);if(FAILED(hr))return hr;
 D3D11_BLEND_DESC bl{};bl.RenderTarget[0].RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
 hr=device_->CreateBlendState(&bl,&blend_);if(FAILED(hr))return hr;
 D3D11_DEPTH_STENCIL_DESC ds{};ds.DepthEnable=FALSE;ds.StencilEnable=FALSE;
 return device_->CreateDepthStencilState(&ds,&depth_);
}
HRESULT FSR1Upscaler::CreateOutput(uint32_t w,uint32_t h,DXGI_FORMAT f) noexcept{
 if(!device_||!w||!h)return E_INVALIDARG;output_srv_.Reset();output_rtv_.Reset();output_.Reset();
 D3D11_TEXTURE2D_DESC td{};td.Width=w;td.Height=h;td.MipLevels=1;td.ArraySize=1;td.Format=f;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;td.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
 HRESULT hr=device_->CreateTexture2D(&td,nullptr,&output_);if(FAILED(hr))return hr;
 hr=device_->CreateRenderTargetView(output_.Get(),nullptr,&output_rtv_);if(FAILED(hr))return hr;
 hr=device_->CreateShaderResourceView(output_.Get(),nullptr,&output_srv_);if(SUCCEEDED(hr)){width_=w;height_=h;}return hr;
}
HRESULT FSR1Upscaler::Upscale(ID3D11DeviceContext* c,ID3D11ShaderResourceView* in,uint32_t iw,uint32_t ih,FSR1Filter f,float sharp) noexcept{
 if(!c||!in||!output_rtv_||!iw||!ih)return E_INVALIDARG;
 C k{{1.f/iw,1.f/ih},{float(width_),float(height_)},sharp,{0,0,0}};c->UpdateSubresource(constants_.Get(),0,nullptr,&k,0,0);
 ID3D11RenderTargetView* rt[]={output_rtv_.Get()};c->OMSetRenderTargets(1,rt,nullptr);D3D11_VIEWPORT vp{0,0,float(width_),float(height_),0,1};c->RSSetViewports(1,&vp);
 c->RSSetState(raster_.Get());c->OMSetBlendState(blend_.Get(),nullptr,0xffffffff);c->OMSetDepthStencilState(depth_.Get(),0);
 c->IASetInputLayout(nullptr);c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 c->VSSetShader(vs_.Get(),nullptr,0);c->PSSetShader(f==FSR1Filter::Bilinear?bilinear_ps_.Get():easu_ps_.Get(),nullptr,0);
 ID3D11Buffer* cb[]={constants_.Get()};c->PSSetConstantBuffers(0,1,cb);ID3D11ShaderResourceView* sr[]={in};c->PSSetShaderResources(0,1,sr);ID3D11SamplerState* ss[]={sampler_.Get()};c->PSSetSamplers(0,1,ss);c->Draw(3,0);
 ID3D11ShaderResourceView* nul[]={nullptr};c->PSSetShaderResources(0,1,nul);c->OMSetRenderTargets(0,nullptr,nullptr);return S_OK;
}
void FSR1Upscaler::Shutdown() noexcept{depth_.Reset();blend_.Reset();raster_.Reset();sampler_.Reset();constants_.Reset();easu_ps_.Reset();bilinear_ps_.Reset();vs_.Reset();output_srv_.Reset();output_rtv_.Reset();output_.Reset();device_.Reset();width_=height_=0;}
}
#endif

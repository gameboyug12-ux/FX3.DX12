#include "XWe/DX/DX11/DX11CutscenePlayer.hpp"
#if defined(_WIN32)
#include <d3dcompiler.h>
#include <cstring>
#pragma comment(lib,"d3dcompiler.lib")
namespace XWe::DX::DX11 {
namespace {
const char* vsSrc=R"(
struct O{float4 p:SV_Position;float2 uv:TEXCOORD0;};
O VSMain(uint id:SV_VertexID){O o;float2 p=float2((id<<1)&2,id&2);o.uv=p;o.p=float4(p*float2(2,-2)+float2(-1,1),0,1);return o;}
)";
const char* psSrc=R"(
Texture2D video:register(t0);SamplerState smp:register(s0);
struct I{float4 p:SV_Position;float2 uv:TEXCOORD0;};
float4 PSMain(I i):SV_Target{return video.Sample(smp,i.uv);}
)";
}
HRESULT DX11CutscenePlayer::Initialize(ID3D11Device* d) noexcept{
 if(!d)return E_INVALIDARG;Shutdown();device_=d;
 Microsoft::WRL::ComPtr<ID3DBlob> v,p,e;
 HRESULT hr=D3DCompile(vsSrc,strlen(vsSrc),nullptr,nullptr,nullptr,"VSMain","vs_5_0",0,0,&v,&e);if(FAILED(hr))return hr;
 hr=device_->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs_);if(FAILED(hr))return hr;
 hr=D3DCompile(psSrc,strlen(psSrc),nullptr,nullptr,nullptr,"PSMain","ps_5_0",0,0,&p,&e);if(FAILED(hr))return hr;
 hr=device_->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&ps_);if(FAILED(hr))return hr;
 D3D11_SAMPLER_DESC sd{};sd.Filter=D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sd.MaxLOD=D3D11_FLOAT32_MAX;
 hr=device_->CreateSamplerState(&sd,&sampler_);if(FAILED(hr))return hr;
 D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
 hr=device_->CreateRasterizerState(&rd,&raster_);if(FAILED(hr))return hr;
 D3D11_BLEND_DESC bd{};bd.RenderTarget[0].RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
 return device_->CreateBlendState(&bd,&blend_);
}
HRESULT DX11CutscenePlayer::CreateVideoSurface(uint32_t w,uint32_t h) noexcept{
 if(!device_||!w||!h)return E_INVALIDARG;frame_srv_.Reset();frame_texture_.Reset();
 D3D11_TEXTURE2D_DESC td{};td.Width=w;td.Height=h;td.MipLevels=1;td.ArraySize=1;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
 HRESULT hr=device_->CreateTexture2D(&td,nullptr,&frame_texture_);if(FAILED(hr))return hr;
 hr=device_->CreateShaderResourceView(frame_texture_.Get(),nullptr,&frame_srv_);if(SUCCEEDED(hr)){video_width_=w;video_height_=h;}return hr;
}
HRESULT DX11CutscenePlayer::UploadFrame(ID3D11DeviceContext* c,const CutsceneFrame& f) noexcept{
 if(!c||!f.pixels||!f.width||!f.height||f.stride<f.width*4)return E_INVALIDARG;
 if(f.width!=video_width_||f.height!=video_height_||!frame_texture_){HRESULT hr=CreateVideoSurface(f.width,f.height);if(FAILED(hr))return hr;}
 c->UpdateSubresource(frame_texture_.Get(),0,nullptr,f.pixels,f.stride,0);return S_OK;
}
HRESULT DX11CutscenePlayer::Render(ID3D11DeviceContext* c,ID3D11RenderTargetView* target,uint32_t w,uint32_t h) noexcept{
 if(!c||!target||!frame_srv_||!vs_||!ps_||!w||!h)return E_INVALIDARG;
 c->OMSetRenderTargets(1,&target,nullptr);D3D11_VIEWPORT vp{0,0,float(w),float(h),0,1};c->RSSetViewports(1,&vp);
 c->RSSetState(raster_.Get());c->OMSetBlendState(blend_.Get(),nullptr,0xffffffff);c->IASetInputLayout(nullptr);c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 c->VSSetShader(vs_.Get(),nullptr,0);c->PSSetShader(ps_.Get(),nullptr,0);ID3D11ShaderResourceView* sr[]={frame_srv_.Get()};c->PSSetShaderResources(0,1,sr);ID3D11SamplerState* ss[]={sampler_.Get()};c->PSSetSamplers(0,1,ss);c->Draw(3,0);
 ID3D11ShaderResourceView* nul[]={nullptr};c->PSSetShaderResources(0,1,nul);c->OMSetRenderTargets(0,nullptr,nullptr);return S_OK;
}
void DX11CutscenePlayer::Shutdown() noexcept{blend_.Reset();raster_.Reset();sampler_.Reset();ps_.Reset();vs_.Reset();frame_srv_.Reset();frame_texture_.Reset();device_.Reset();video_width_=video_height_=0;playback_time_=0;}
}
#endif

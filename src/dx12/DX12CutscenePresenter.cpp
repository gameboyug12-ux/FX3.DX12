#include "XWe/DX/DX12/DX12CutscenePresenter.hpp"
#if defined(_WIN32)
#include <cstring>
namespace XWe::DX::DX12 {
HRESULT DX12CutscenePresenter::Initialize(ID3D12Device* d,DXGI_FORMAT f) noexcept{if(!d)return E_INVALIDARG;Shutdown();device_=d;format_=f;return S_OK;}
HRESULT DX12CutscenePresenter::CreateUploadTexture(uint32_t w,uint32_t h) noexcept{
 if(!device_||!w||!h)return E_INVALIDARG;texture_.Reset();upload_.Reset();
 D3D12_RESOURCE_DESC td{};td.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;td.Width=w;td.Height=h;td.DepthOrArraySize=1;td.MipLevels=1;td.Format=format_;td.SampleDesc.Count=1;td.Layout=D3D12_TEXTURE_LAYOUT_UNKNOWN;td.Flags=D3D12_RESOURCE_FLAG_NONE;
 D3D12_HEAP_PROPERTIES hp{};hp.Type=D3D12_HEAP_TYPE_DEFAULT;
 HRESULT hr=device_->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&td,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&texture_));if(FAILED(hr))return hr;
 D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp{};UINT rows=0;UINT64 rowbytes=0,total=0;device_->GetCopyableFootprints(&td,0,1,0,&fp,&rows,&rowbytes,&total);
 hp.Type=D3D12_HEAP_TYPE_UPLOAD;D3D12_RESOURCE_DESC bd{};bd.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;bd.Width=total;bd.Height=1;bd.DepthOrArraySize=1;bd.MipLevels=1;bd.SampleDesc.Count=1;bd.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
 hr=device_->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&bd,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&upload_));
 if(SUCCEEDED(hr)){width_=w;height_=h;}else texture_.Reset();return hr;
}
HRESULT DX12CutscenePresenter::UploadRGBA(const uint8_t* p,uint32_t w,uint32_t h,uint32_t stride) noexcept{
 if(!p||stride<w*4)return E_INVALIDARG;if(w!=width_||h!=height_||!texture_){HRESULT hr=CreateUploadTexture(w,h);if(FAILED(hr))return hr;}
 D3D12_RESOURCE_DESC td=texture_->GetDesc();D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp{};UINT rows=0;UINT64 rowbytes=0,total=0;device_->GetCopyableFootprints(&td,0,1,0,&fp,&rows,&rowbytes,&total);
 uint8_t* mapped=nullptr;D3D12_RANGE read{0,0};HRESULT hr=upload_->Map(0,&read,reinterpret_cast<void**>(&mapped));if(FAILED(hr))return hr;
 for(uint32_t y=0;y<h;++y)std::memcpy(mapped+fp.Offset+y*fp.Footprint.RowPitch,p+y*stride,w*4);
 D3D12_RANGE written{0,static_cast<SIZE_T>(total)};upload_->Unmap(0,&written);return S_OK;
}
HRESULT DX12CutscenePresenter::RecordPresent(ID3D12GraphicsCommandList* l,D3D12_GPU_DESCRIPTOR_HANDLE srv,D3D12_CPU_DESCRIPTOR_HANDLE target,uint32_t tw,uint32_t th) noexcept{
 if(!l||!texture_||!tw||!th)return E_INVALIDARG;
 D3D12_RESOURCE_BARRIER b{};
 if(shader_read_state_){b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;b.Transition.pResource=texture_.Get();b.Transition.Subresource=D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;b.Transition.StateBefore=D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;b.Transition.StateAfter=D3D12_RESOURCE_STATE_COPY_DEST;l->ResourceBarrier(1,&b);}
 D3D12_TEXTURE_COPY_LOCATION dst{};dst.pResource=texture_.Get();dst.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;dst.SubresourceIndex=0;
 D3D12_TEXTURE_COPY_LOCATION src{};src.pResource=upload_.Get();src.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
 D3D12_RESOURCE_DESC td=texture_->GetDesc();device_->GetCopyableFootprints(&td,0,1,0,&src.PlacedFootprint,nullptr,nullptr,nullptr);
 l->CopyTextureRegion(&dst,0,0,0,&src,nullptr);
 b={};b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;b.Transition.pResource=texture_.Get();b.Transition.Subresource=D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;b.Transition.StateBefore=D3D12_RESOURCE_STATE_COPY_DEST;b.Transition.StateAfter=D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;l->ResourceBarrier(1,&b);shader_read_state_=true;
 // Caller owns PSO/root signature/descriptor heap and fullscreen draw; bind texture descriptor and viewport.
 l->SetGraphicsRootDescriptorTable(0,srv);D3D12_VIEWPORT vp{0,0,float(tw),float(th),0,1};D3D12_RECT sc{0,0,LONG(tw),LONG(th)};l->RSSetViewports(1,&vp);l->RSSetScissorRects(1,&sc);return S_OK;
}
void DX12CutscenePresenter::Shutdown() noexcept{upload_.Reset();texture_.Reset();device_.Reset();width_=height_=0;}
}
#endif

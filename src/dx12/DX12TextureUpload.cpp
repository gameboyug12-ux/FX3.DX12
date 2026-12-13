#include "XWe/DX/DX12/DX12TextureUpload.hpp"
#include <algorithm>
#include <cstring>
#include <limits>
namespace XWe::DX::DX12 {
HRESULT DX12TextureUpload::RGBA8MipChain(ID3D12Device* d,ID3D12GraphicsCommandList* list,
 const std::vector<XWe::Assets::ImageRGBA>& mips,Microsoft::WRL::ComPtr<ID3D12Resource>& texture,
 Microsoft::WRL::ComPtr<ID3D12Resource>& upload) noexcept {
 texture.Reset();upload.Reset();if(!d||!list||mips.empty()||mips.size()>15)return E_INVALIDARG;
 UINT w=mips[0].width,h=mips[0].height;if(!w||!h||w>16384||h>16384)return E_INVALIDARG;
 for(size_t i=0;i<mips.size();++i){const auto& im=mips[i];if(!im.Valid()||im.width!=w||im.height!=h)return E_INVALIDARG;w=w>1?w/2:1;h=h>1?h/2:1;}
 D3D12_RESOURCE_DESC td{};td.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;td.Width=mips[0].width;td.Height=mips[0].height;
 td.DepthOrArraySize=1;td.MipLevels=static_cast<UINT16>(mips.size());td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;td.Layout=D3D12_TEXTURE_LAYOUT_UNKNOWN;
 D3D12_HEAP_PROPERTIES def{};def.Type=D3D12_HEAP_TYPE_DEFAULT;def.CreationNodeMask=def.VisibleNodeMask=1;
 HRESULT hr=d->CreateCommittedResource(&def,D3D12_HEAP_FLAG_NONE,&td,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&texture));if(FAILED(hr))return hr;
 std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> fp(mips.size());std::vector<UINT> rows(mips.size());std::vector<UINT64> rowBytes(mips.size());UINT64 total=0;
 d->GetCopyableFootprints(&td,0,static_cast<UINT>(mips.size()),0,fp.data(),rows.data(),rowBytes.data(),&total);if(!total||total>std::numeric_limits<UINT>::max()){texture.Reset();return E_INVALIDARG;}
 D3D12_RESOURCE_DESC bd{};bd.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;bd.Width=total;bd.Height=1;bd.DepthOrArraySize=1;bd.MipLevels=1;bd.SampleDesc.Count=1;bd.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
 D3D12_HEAP_PROPERTIES up{};up.Type=D3D12_HEAP_TYPE_UPLOAD;up.CreationNodeMask=up.VisibleNodeMask=1;
 hr=d->CreateCommittedResource(&up,D3D12_HEAP_FLAG_NONE,&bd,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&upload));if(FAILED(hr)){texture.Reset();return hr;}
 void* mapped=nullptr;hr=upload->Map(0,nullptr,&mapped);if(FAILED(hr)){upload.Reset();texture.Reset();return hr;}
 for(UINT i=0;i<mips.size();++i){const auto& im=mips[i];auto* dst=static_cast<unsigned char*>(mapped)+fp[i].Offset;const size_t row=static_cast<size_t>(im.width)*4;
  if(rowBytes[i]!=row||rows[i]!=im.height){upload->Unmap(0,nullptr);upload.Reset();texture.Reset();return E_INVALIDARG;}
  for(UINT y=0;y<rows[i];++y)std::memcpy(dst+static_cast<size_t>(y)*fp[i].Footprint.RowPitch,im.pixels.data()+static_cast<size_t>(y)*row,row);
 }
 upload->Unmap(0,nullptr);
 for(UINT i=0;i<mips.size();++i){D3D12_TEXTURE_COPY_LOCATION src{};src.pResource=upload.Get();src.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;src.PlacedFootprint=fp[i];D3D12_TEXTURE_COPY_LOCATION dst{};dst.pResource=texture.Get();dst.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;dst.SubresourceIndex=i;list->CopyTextureRegion(&dst,0,0,0,&src,nullptr);}
 D3D12_RESOURCE_BARRIER b{};b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;b.Transition.pResource=texture.Get();b.Transition.Subresource=D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;b.Transition.StateBefore=D3D12_RESOURCE_STATE_COPY_DEST;b.Transition.StateAfter=D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;list->ResourceBarrier(1,&b);return S_OK;
}
}

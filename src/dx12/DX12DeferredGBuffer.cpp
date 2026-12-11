#ifdef _WIN32
#include "XWe/DX/DX12/DX12DeferredGBuffer.hpp"
namespace XWe::DX::DX12 {
HRESULT DX12DeferredGBuffer::Create(ID3D12Device* device,UINT width,UINT height) noexcept {
    if(!device||!width||!height) return E_INVALIDARG;
    const UINT64 count=static_cast<UINT64>(width)*height;
    if(count>UINT64_MAX/sizeof(GBufferPixel)) return E_INVALIDARG;
    const UINT64 bytes=count*sizeof(GBufferPixel);
    D3D12_HEAP_PROPERTIES heap{}; heap.Type=D3D12_HEAP_TYPE_DEFAULT;
    heap.CreationNodeMask=1; heap.VisibleNodeMask=1;
    D3D12_RESOURCE_DESC desc{}; desc.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width=bytes; desc.Height=1; desc.DepthOrArraySize=1; desc.MipLevels=1;
    desc.SampleDesc.Count=1; desc.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    desc.Flags=D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    Microsoft::WRL::ComPtr<ID3D12Resource> candidate;
    HRESULT hr=device->CreateCommittedResource(&heap,D3D12_HEAP_FLAG_NONE,&desc,
        D3D12_RESOURCE_STATE_UNORDERED_ACCESS,nullptr,IID_PPV_ARGS(&candidate));
    if(FAILED(hr)) return hr;
    buffer_=std::move(candidate); width_=width; height_=height; byte_size_=bytes;
    return S_OK;
}
HRESULT DX12DeferredGBuffer::CreateUAV(ID3D12Device* device,D3D12_CPU_DESCRIPTOR_HANDLE handle) const noexcept {
    if(!device||!buffer_||!handle.ptr) return E_INVALIDARG;
    D3D12_UNORDERED_ACCESS_VIEW_DESC d{}; d.ViewDimension=D3D12_UAV_DIMENSION_BUFFER;
    d.Format=DXGI_FORMAT_UNKNOWN; d.Buffer.NumElements=width_*height_; d.Buffer.StructureByteStride=sizeof(GBufferPixel);
    device->CreateUnorderedAccessView(buffer_.Get(),nullptr,&d,handle); return S_OK;
}
HRESULT DX12DeferredGBuffer::CreateSRV(ID3D12Device* device,D3D12_CPU_DESCRIPTOR_HANDLE handle) const noexcept {
    if(!device||!buffer_||!handle.ptr) return E_INVALIDARG;
    D3D12_SHADER_RESOURCE_VIEW_DESC d{}; d.ViewDimension=D3D12_SRV_DIMENSION_BUFFER;
    d.Format=DXGI_FORMAT_UNKNOWN; d.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    d.Buffer.NumElements=width_*height_; d.Buffer.StructureByteStride=sizeof(GBufferPixel);
    device->CreateShaderResourceView(buffer_.Get(),&d,handle); return S_OK;
}
HRESULT DX12DeferredGBuffer::Transition(ID3D12GraphicsCommandList* list,D3D12_RESOURCE_STATES before,
    D3D12_RESOURCE_STATES after) const noexcept {
    if(!list||!buffer_) return E_INVALIDARG;
    D3D12_RESOURCE_BARRIER b{}; b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource=buffer_.Get(); b.Transition.StateBefore=before; b.Transition.StateAfter=after;
    b.Transition.Subresource=D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    list->ResourceBarrier(1,&b); return S_OK;
}
}
#endif

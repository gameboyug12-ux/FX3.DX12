#ifdef _WIN32
#include "XWe/DX/DX12/DX12DeferredPipeline.hpp"

namespace XWe::DX::DX12 {
HRESULT DX12DeferredPipeline::Initialize(ID3D12Device* device,const wchar_t* path) noexcept {
    if(!device||!path||!*path) return E_INVALIDARG;
    HRESULT hr=raytracing_.Initialize(device);
    if(FAILED(hr)) return hr;
    hr=raytracing_.CreateDeferredPipeline(path);
    if(FAILED(hr)) return hr;
    return sbt_.Create(device,raytracing_.PipelineProperties(),L"RayGen",L"Miss",
                       L"TriangleHitGroup");
}
HRESULT DX12DeferredPipeline::Dispatch(ID3D12GraphicsCommandList4* list,
    ID3D12DescriptorHeap* heap,D3D12_GPU_DESCRIPTOR_HANDLE srvTable,
    D3D12_GPU_DESCRIPTOR_HANDLE uavTable,UINT width,UINT height,UINT depth) noexcept {
    if(!raytracing_.IsPipelineReady()||!sbt_.Resource()) return E_UNEXPECTED;
    if(!width||!height||!depth||!srvTable.ptr||!uavTable.ptr) return E_INVALIDARG;
    const auto& desc=sbt_.DispatchDescription(width,height,depth);
    return dispatch_.Dispatch(list,raytracing_.Pipeline(),raytracing_.GlobalRootSignature(),
        heap,srvTable,uavTable,desc);
}
}
#endif

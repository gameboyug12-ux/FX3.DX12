#pragma once
#ifdef _WIN32
#include "DX12RaytracingApi.hpp"
#include "DX12RaytracingDispatch.hpp"
#include <d3d12.h>

namespace XWe::DX::DX12 {
// Owns the DXR state object and SBT. Caller owns descriptor heap/resources and
// must bind exactly 16 contiguous SRVs (t0..t15) plus a separate u0 UAV table.
class DX12DeferredPipeline final {
public:
    HRESULT Initialize(ID3D12Device* device, const wchar_t* dxil_library_path) noexcept;
    HRESULT Dispatch(ID3D12GraphicsCommandList4* command_list,
        ID3D12DescriptorHeap* shader_visible_heap,
        D3D12_GPU_DESCRIPTOR_HANDLE srv_table_16,
        D3D12_GPU_DESCRIPTOR_HANDLE output_uav_table,
        UINT width, UINT height, UINT depth = 1) noexcept;
    ID3D12StateObject* StateObject() const noexcept { return raytracing_.Pipeline(); }
    ID3D12RootSignature* RootSignature() const noexcept { return raytracing_.GlobalRootSignature(); }
private:
    DX12RaytracingApi raytracing_;
    DX12ShaderBindingTable sbt_;
    DX12RaytracingDispatch dispatch_;
};
}
#endif

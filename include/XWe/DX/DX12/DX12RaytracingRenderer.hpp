#pragma once
#ifdef _WIN32
#include "DX12AccelerationStructure.hpp"
#include "DX12RaytracingApi.hpp"
#include "DX12RaytracingDispatch.hpp"
#include "DX12ShaderBindingTable.hpp"
#include <array>
#include <vector>

namespace XWe::DX::DX12 {

// One instance of the currently attached BLAS. Transform is row-major 3x4
// affine data as required by D3D12_RAYTRACING_INSTANCE_DESC.
struct DX12RTInstance final {
    std::array<float, 12> transform{
        1,0,0, 0,1,0, 0,0,1, 0,0,0
    };
    UINT instance_id = 0;
    UINT hit_group_contribution = 0;
    UINT8 mask = 0xFF;
};

class DX12RaytracingRenderer final {
public:
    HRESULT Initialize(ID3D12Device* device) noexcept;
    HRESULT CreatePipeline(const std::wstring& dxil_library,
        UINT scene_srv_count = DX12RaytracingApi::PathTraceSrvDescriptorCount) noexcept;
    HRESULT BuildTriangleBLAS(ID3D12GraphicsCommandList4* command_list,
        ID3D12Resource* vertex_buffer, UINT vertex_count, UINT vertex_stride,
        ID3D12Resource* index_buffer = nullptr, UINT index_count = 0,
        DXGI_FORMAT index_format = DXGI_FORMAT_R32_UINT) noexcept;
    HRESULT BuildTLAS(ID3D12GraphicsCommandList4* command_list,
        const std::vector<DX12RTInstance>& instances) noexcept;
    HRESULT CreateTLAS_SRV(ID3D12Device* device,
        D3D12_CPU_DESCRIPTOR_HANDLE destination) const noexcept;
    HRESULT CreateShaderBindingTable() noexcept;
    HRESULT Dispatch(ID3D12GraphicsCommandList4* command_list,
        ID3D12DescriptorHeap* shader_visible_heap,
        D3D12_GPU_DESCRIPTOR_HANDLE scene_srv_table,
        D3D12_GPU_DESCRIPTOR_HANDLE output_uav_table,
        UINT width, UINT height, UINT depth = 1) const noexcept;

    bool IsSupported() const noexcept { return pipeline_.IsSupported(); }
    bool IsPipelineReady() const noexcept { return pipeline_.IsPipelineReady(); }
    bool HasBLAS() const noexcept { return blas_.Address() != 0; }
    bool HasTLAS() const noexcept { return tlas_.Address() != 0; }
    ID3D12StateObject* Pipeline() const noexcept { return pipeline_.Pipeline(); }
    ID3D12Resource* TLASResource() const noexcept { return tlas_.Result(); }
    D3D12_GPU_VIRTUAL_ADDRESS BLASAddress() const noexcept { return blas_.Address(); }
    D3D12_GPU_VIRTUAL_ADDRESS TLASAddress() const noexcept { return tlas_.Address(); }

private:
    DX12RaytracingApi pipeline_;
    DX12AccelerationStructure blas_;
    DX12AccelerationStructure tlas_;
    DX12ShaderBindingTable sbt_;
    DX12RaytracingDispatch dispatch_;
    bool sbt_ready_ = false;
};
} // namespace XWe::DX::DX12
#endif

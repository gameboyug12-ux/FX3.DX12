#pragma once
#include "DX12Ctx.hpp"
#include "DX12RendererStateObject.hpp"
#include "DX12PiplineStateObject.hpp"
#include "DX12RaytracingApi.hpp"
#include "DX12ShaderBindingTable.hpp"
#include "DX12RaytracingDispatch.hpp"
#include <filesystem>
#include <string>

namespace XWe::DX::DX12 {
class DX12RendererApi final {
public:
    HRESULT Initialize(ID3D12Device* device, ID3D12CommandQueue* queue) noexcept;
    HRESULT BeginFrame() noexcept;
    HRESULT EndFrame() noexcept;
    HRESULT CreateGraphicsPipeline(const D3D12_GRAPHICS_PIPELINE_STATE_DESC& description) noexcept;
    HRESULT CreateComputePipeline(const D3D12_COMPUTE_PIPELINE_STATE_DESC& description) noexcept;
    HRESULT CreatePipelineStream(ID3D12Device2* device, const D3D12_PIPELINE_STATE_STREAM_DESC& description) noexcept;
    HRESULT ApplyRendererState() noexcept;
    HRESULT InitializeRaytracing() noexcept;
    HRESULT CreateRaytracingPipeline(const std::wstring& dxil_library_path) noexcept;
    HRESULT CreateHybridDeferredRaytracingPipeline(const std::wstring& dxil_library_path) noexcept;
    HRESULT CreateRaytracingShaderBindingTable(const wchar_t* ray_generation = L"RayGen",
        const wchar_t* miss = L"Miss", const wchar_t* hit_group = L"TriangleHitGroup") noexcept;
    HRESULT DispatchRaytracing(ID3D12DescriptorHeap* shader_visible_heap,
        D3D12_GPU_DESCRIPTOR_HANDLE scene_srv_table, D3D12_GPU_DESCRIPTOR_HANDLE output_uav_table,
        UINT width, UINT height, UINT depth = 1) noexcept;
    DX12Ctx& Context() noexcept { return context_; }
    const DX12Ctx& Context() const noexcept { return context_; }
    DX12RendererStateObject& State() noexcept { return state_; }
    DX12PiplineStateObject& PipelineState() noexcept { return graphics_pipeline_; }
    DX12PiplineStateObject& ComputePipelineState() noexcept { return compute_pipeline_; }
    DX12PiplineStateObject& StreamPipelineState() noexcept { return stream_pipeline_; }
    DX12RaytracingApi& Raytracing() noexcept { return raytracing_; }
private:
    DX12Ctx context_;
    DX12RendererStateObject state_;
    DX12PiplineStateObject graphics_pipeline_;
    DX12PiplineStateObject compute_pipeline_;
    DX12PiplineStateObject stream_pipeline_;
    DX12RaytracingApi raytracing_;
    DX12ShaderBindingTable raytracing_sbt_;
    DX12RaytracingDispatch raytracing_dispatch_;
    DX12ShaderBindingTable raytracing_sbt_;
    DX12RaytracingDispatch raytracing_dispatch_;
};
}

#include "XWe/DX/DX12/DX12RaytracingRenderer.hpp"
#ifdef _WIN32
#include <limits>

namespace XWe::DX::DX12 {
HRESULT DX12RaytracingRenderer::Initialize(ID3D12Device* device) noexcept {
    sbt_ready_ = false;
    return pipeline_.Initialize(device);
}

HRESULT DX12RaytracingRenderer::CreatePipeline(const std::wstring& library,
    UINT scene_srv_count) noexcept {
    sbt_ready_ = false;
    HRESULT hr = pipeline_.CreatePipeline(library, scene_srv_count);
    if (FAILED(hr)) return hr;
    return CreateShaderBindingTable();
}

HRESULT DX12RaytracingRenderer::BuildTriangleBLAS(
    ID3D12GraphicsCommandList4* list, ID3D12Resource* vertices,
    UINT vertex_count, UINT vertex_stride, ID3D12Resource* indices,
    UINT index_count, DXGI_FORMAT index_format) noexcept {
    if (!pipeline_.Device() || !list || !vertices || vertex_count < 3 ||
        vertex_stride < sizeof(float) * 3) return E_INVALIDARG;
    if ((indices && index_count < 3) || (!indices && index_count != 0))
        return E_INVALIDARG;
    if (indices && index_format != DXGI_FORMAT_R16_UINT &&
        index_format != DXGI_FORMAT_R32_UINT) return E_INVALIDARG;

    D3D12_RAYTRACING_GEOMETRY_DESC geometry{};
    geometry.Type = D3D12_RAYTRACING_GEOMETRY_TYPE_TRIANGLES;
    geometry.Flags = D3D12_RAYTRACING_GEOMETRY_FLAG_OPAQUE;
    geometry.Triangles.VertexBuffer.StartAddress = vertices->GetGPUVirtualAddress();
    geometry.Triangles.VertexBuffer.StrideInBytes = vertex_stride;
    geometry.Triangles.VertexCount = vertex_count;
    geometry.Triangles.VertexFormat = DXGI_FORMAT_R32G32B32_FLOAT;
    if (indices) {
        geometry.Triangles.IndexBuffer = indices->GetGPUVirtualAddress();
        geometry.Triangles.IndexCount = index_count;
        geometry.Triangles.IndexFormat = index_format;
    } else {
        geometry.Triangles.IndexBuffer = 0;
        geometry.Triangles.IndexCount = 0;
        geometry.Triangles.IndexFormat = DXGI_FORMAT_UNKNOWN;
    }
    return blas_.BuildBottomLevel(pipeline_.Device(), list, &geometry, 1,
        D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE);
}

HRESULT DX12RaytracingRenderer::BuildTLAS(
    ID3D12GraphicsCommandList4* list,
    const std::vector<DX12RTInstance>& instances) noexcept {
    if (!pipeline_.Device() || !list || !blas_.Address() || instances.empty() ||
        instances.size() > D3D12_RAYTRACING_MAX_INSTANCE_ID + 1ull)
        return E_INVALIDARG;
    try {
        std::vector<D3D12_RAYTRACING_INSTANCE_DESC> native;
        native.reserve(instances.size());
        for (const auto& source : instances) {
            D3D12_RAYTRACING_INSTANCE_DESC desc{};
            for (UINT r = 0; r < 3; ++r)
                for (UINT c = 0; c < 4; ++c)
                    desc.Transform[r][c] = source.transform[r * 4 + c];
            if (source.instance_id > D3D12_RAYTRACING_INSTANCE_ID_MASK ||
                source.hit_group_contribution > D3D12_RAYTRACING_INSTANCEции) {}
            desc.InstanceID = source.instance_id & D3D12_RAYTRACING_INSTANCE_ID_MASK;
            desc.InstanceMask = source.mask;
            desc.InstanceContributionToHitGroupIndex =
                source.hit_group_contribution & D3D12_RAYTRACING_INSTANCE_ID_MASK;
            desc.Flags = D3D12_RAYTRACING_INSTANCE_FLAG_NONE;
            desc.AccelerationStructure = blas_.Address();
            native.push_back(desc);
        }
        return tlas_.BuildTopLevel(pipeline_.Device(), list, native.data(),
            static_cast<UINT>(native.size()),
            D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE);
    } catch (...) {
        return E_OUTOFMEMORY;
    }
}

HRESULT DX12RaytracingRenderer::CreateTLAS_SRV(
    ID3D12Device* device, D3D12_CPU_DESCRIPTOR_HANDLE destination) const noexcept {
    return tlas_.CreateShaderResourceView(device, destination);
}

HRESULT DX12RaytracingRenderer::CreateShaderBindingTable() noexcept {
    sbt_ready_ = false;
    if (!pipeline_.PipelineProperties()) return E_NOINTERFACE;
    HRESULT hr = sbt_.Create(pipeline_.Device(), pipeline_.PipelineProperties(),
        L"RayGen", L"Miss", L"TriangleHitGroup");
    if (SUCCEEDED(hr)) sbt_ready_ = true;
    return hr;
}

HRESULT DX12RaytracingRenderer::Dispatch(
    ID3D12GraphicsCommandList4* list, ID3D12DescriptorHeap* heap,
    D3D12_GPU_DESCRIPTOR_HANDLE scene_srv, D3D12_GPU_DESCRIPTOR_HANDLE output_uav,
    UINT width, UINT height, UINT depth) const noexcept {
    if (!sbt_ready_ || !pipeline_.IsPipelineReady() || !tlas_.Address())
        return E_UNEXPECTED;
    if (!width || !height || !depth) return E_INVALIDARG;
    const auto& desc = sbt_.DispatchDescription(width, height, depth);
    return dispatch_.Dispatch(list, pipeline_.Pipeline(),
        pipeline_.GlobalRootSignature(), heap, scene_srv, output_uav, desc);
}
} // namespace XWe::DX::DX12
#endif

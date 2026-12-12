#include "XWe/Physics/DX12ComputePhysicsBackend.hpp"

#include <d3d12.h>
#include <d3dcompiler.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <cstring>
#include <fstream>
#include <limits>
#include <vector>

namespace XWe::Physics {
namespace {
using Microsoft::WRL::ComPtr;

HRESULT CreateBuffer(ID3D12Device* device, D3D12_HEAP_TYPE heap_type,
    D3D12_RESOURCE_FLAGS flags, D3D12_RESOURCE_STATES initial_state,
    UINT64 bytes, ID3D12Resource** resource) noexcept {
    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = heap_type;
    heap.CreationNodeMask = 1;
    heap.VisibleNodeMask = 1;
    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = bytes;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.Format = DXGI_FORMAT_UNKNOWN;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    desc.Flags = flags;
    return device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
        initial_state, nullptr, IID_PPV_ARGS(resource));
}
}

DX12ComputePhysicsBackend::~DX12ComputePhysicsBackend() { Shutdown(); }

HRESULT DX12ComputePhysicsBackend::Initialize(
    ID3D12Device* device, const std::filesystem::path& compiled_shader) noexcept {
    if (!device) return E_INVALIDARG;
    Shutdown();
    try {
        device_ = device;
        D3D12_COMMAND_QUEUE_DESC queue_desc{};
        queue_desc.Type = D3D12_COMMAND_LIST_TYPE_COMPUTE;
        HRESULT hr = device_->CreateCommandQueue(&queue_desc, IID_PPV_ARGS(&queue_));
        if (FAILED(hr)) { Shutdown(); return hr; }

        D3D12_DESCRIPTOR_HEAP_DESC heap_desc{};
        heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        heap_desc.NumDescriptors = 2; // t0 SRV, u0 UAV
        heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        hr = device_->CreateDescriptorHeap(&heap_desc, IID_PPV_ARGS(&descriptor_heap_));
        if (FAILED(hr)) { Shutdown(); return hr; }

        D3D12_DESCRIPTOR_RANGE ranges[2]{};
        ranges[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        ranges[0].NumDescriptors = 1;
        ranges[0].BaseShaderRegister = 0;
        ranges[0].OffsetInDescriptorsFromTableStart = 0;
        ranges[1].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
        ranges[1].NumDescriptors = 1;
        ranges[1].BaseShaderRegister = 0;
        ranges[1].OffsetInDescriptorsFromTableStart = 1;

        D3D12_ROOT_PARAMETER params[2]{};
        params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
        params[0].Descriptor.ShaderRegister = 0;
        params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        params[1].DescriptorTable.NumDescriptorRanges = 2;
        params[1].DescriptorTable.pDescriptorRanges = ranges;
        params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

        D3D12_ROOT_SIGNATURE_DESC root_desc{};
        root_desc.NumParameters = 2;
        root_desc.pParameters = params;
        ComPtr<ID3DBlob> serialized, errors;
        hr = D3D12SerializeRootSignature(&root_desc, D3D12_ROOT_SIGNATURE_VERSION_1,
            &serialized, &errors);
        if (FAILED(hr)) { Shutdown(); return hr; }
        hr = device_->CreateRootSignature(0, serialized->GetBufferPointer(),
            serialized->GetBufferSize(), IID_PPV_ARGS(&root_signature_));
        if (FAILED(hr)) { Shutdown(); return hr; }

        std::ifstream file(compiled_shader, std::ios::binary | std::ios::ate);
        if (!file) { Shutdown(); return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND); }
        const auto file_size = file.tellg();
        if (file_size <= 0) { Shutdown(); return E_FAIL; }
        std::vector<char> shader(static_cast<std::size_t>(file_size));
        file.seekg(0);
        file.read(shader.data(), static_cast<std::streamsize>(shader.size()));
        if (!file) { Shutdown(); return E_FAIL; }

        D3D12_COMPUTE_PIPELINE_STATE_DESC pso{};
        pso.pRootSignature = root_signature_.Get();
        pso.CS = {shader.data(), shader.size()};
        hr = device_->CreateComputePipelineState(&pso, IID_PPV_ARGS(&pipeline_));
        if (FAILED(hr)) { Shutdown(); return hr; }

        hr = device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_COMPUTE,
            IID_PPV_ARGS(&allocator_));
        if (FAILED(hr)) { Shutdown(); return hr; }
        hr = device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_COMPUTE,
            allocator_.Get(), pipeline_.Get(), IID_PPV_ARGS(&command_list_));
        if (FAILED(hr)) { Shutdown(); return hr; }
        hr = command_list_->Close();
        if (FAILED(hr)) { Shutdown(); return hr; }
        hr = device_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_));
        if (FAILED(hr)) { Shutdown(); return hr; }
        fence_event_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!fence_event_) { hr = HRESULT_FROM_WIN32(GetLastError()); Shutdown(); return hr; }

        hr = CreateBuffer(device_.Get(), D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_FLAG_NONE,
            D3D12_RESOURCE_STATE_GENERIC_READ, 256, &constants_buffer_);
        if (FAILED(hr)) { Shutdown(); return hr; }
        void* mapped = nullptr;
        D3D12_RANGE no_read{0, 0};
        hr = constants_buffer_->Map(0, &no_read, &mapped);
        if (FAILED(hr)) { Shutdown(); return hr; }
        mapped_constants_ = static_cast<Constants*>(mapped);
        static_assert(sizeof(PhysicsGpuBody) == 48, "GPU body ABI must match HLSL StructuredBuffer layout");
        static_assert(sizeof(Constants) == 32, "HLSL constant-buffer packing must match CPU layout");
        return S_OK;
    } catch (...) {
        Shutdown();
        return E_OUTOFMEMORY;
    }
}

HRESULT DX12ComputePhysicsBackend::EnsureCapacity(std::uint32_t required) noexcept {
    if (required <= capacity_) return S_OK;
    if (!device_ || !queue_) return E_UNEXPECTED;
    HRESULT hr = WaitForGpu();
    if (FAILED(hr)) return hr;

    if (mapped_upload_ && upload_buffer_) upload_buffer_->Unmap(0, nullptr);
    if (mapped_readback_ && readback_buffer_) readback_buffer_->Unmap(0, nullptr);
    mapped_upload_ = nullptr;
    mapped_readback_ = nullptr;
    body_buffer_.Reset();
    output_buffer_.Reset();
    upload_buffer_.Reset();
    readback_buffer_.Reset();
    capacity_ = 0;

    std::uint32_t cap = std::max(64u, capacity_);
    while (cap < required) {
        if (cap > (std::numeric_limits<std::uint32_t>::max)() / 2) { cap = required; break; }
        cap *= 2;
    }
    const UINT64 bytes = static_cast<UINT64>(cap) * sizeof(PhysicsGpuBody);
    hr = CreateBuffer(device_.Get(), D3D12_HEAP_TYPE_DEFAULT,
        D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST, bytes, &body_buffer_);
    if (FAILED(hr)) return hr;
    hr = CreateBuffer(device_.Get(), D3D12_HEAP_TYPE_DEFAULT,
        D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_DEST,
        bytes, &output_buffer_);
    if (FAILED(hr)) return hr;
    hr = CreateBuffer(device_.Get(), D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_FLAG_NONE,
        D3D12_RESOURCE_STATE_GENERIC_READ, bytes, &upload_buffer_);
    if (FAILED(hr)) return hr;
    hr = CreateBuffer(device_.Get(), D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_FLAG_NONE,
        D3D12_RESOURCE_STATE_COPY_DEST, bytes, &readback_buffer_);
    if (FAILED(hr)) return hr;

    void* ptr = nullptr;
    D3D12_RANGE no_read{0, 0};
    hr = upload_buffer_->Map(0, &no_read, &ptr);
    if (FAILED(hr)) return hr;
    mapped_upload_ = static_cast<PhysicsGpuBody*>(ptr);
    D3D12_RANGE read_range{0, static_cast<SIZE_T>(bytes)};
    hr = readback_buffer_->Map(0, &read_range, &ptr);
    if (FAILED(hr)) return hr;
    mapped_readback_ = static_cast<PhysicsGpuBody*>(ptr);

    const UINT increment = device_->GetDescriptorHandleIncrementSize(
        D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    auto cpu = descriptor_heap_->GetCPUDescriptorHandleForHeapStart();
    D3D12_SHADER_RESOURCE_VIEW_DESC srv{};
    srv.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srv.Format = DXGI_FORMAT_UNKNOWN;
    srv.Buffer.NumElements = cap;
    srv.Buffer.StructureByteStride = sizeof(PhysicsGpuBody);
    device_->CreateShaderResourceView(body_buffer_.Get(), &srv, cpu);

    cpu.ptr += increment;
    D3D12_UNORDERED_ACCESS_VIEW_DESC uav{};
    uav.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    uav.Format = DXGI_FORMAT_UNKNOWN;
    uav.Buffer.NumElements = cap;
    uav.Buffer.StructureByteStride = sizeof(PhysicsGpuBody);
    device_->CreateUnorderedAccessView(output_buffer_.Get(), nullptr, &uav, cpu);
    capacity_ = cap;
    return S_OK;
}

HRESULT DX12ComputePhysicsBackend::Step(
    PhysicsObjectRegistry& registry, float dt, Gameplay::Vec3 gravity) noexcept {
    if (!IsInitialized() || !mapped_constants_ || !std::isfinite(dt) || dt <= 0.0f || dt > 0.25f ||
        !std::isfinite(gravity.x) || !std::isfinite(gravity.y) || !std::isfinite(gravity.z))
        return E_INVALIDARG;
    try {
        auto snapshot = registry.BuildGpuBodySnapshot();
        if (snapshot.empty()) return S_OK;
        if (snapshot.size() > (std::numeric_limits<std::uint32_t>::max)()) return E_INVALIDARG;
        const UINT count = static_cast<UINT>(snapshot.size());
        HRESULT hr = EnsureCapacity(count);
        if (FAILED(hr)) return hr;
        hr = WaitForGpu();
        if (FAILED(hr)) return hr;

        std::memcpy(mapped_upload_, snapshot.data(), snapshot.size() * sizeof(PhysicsGpuBody));
        mapped_constants_->delta_seconds = dt;
        mapped_constants_->gravity[0] = gravity.x;
        mapped_constants_->gravity[1] = gravity.y;
        mapped_constants_->gravity[2] = gravity.z;
        mapped_constants_->body_count = count;
        std::fill(std::begin(mapped_constants_->padding), std::end(mapped_constants_->padding), 0u);

        hr = allocator_->Reset();
        if (FAILED(hr)) return hr;
        hr = command_list_->Reset(allocator_.Get(), pipeline_.Get());
        if (FAILED(hr)) return hr;
        const UINT64 bytes = static_cast<UINT64>(count) * sizeof(PhysicsGpuBody);
        command_list_->CopyBufferRegion(body_buffer_.Get(), 0, upload_buffer_.Get(), 0, bytes);

        D3D12_RESOURCE_BARRIER initial[2]{};
        initial[0].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        initial[0].Transition.pResource = body_buffer_.Get();
        initial[0].Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        initial[0].Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
        initial[0].Transition.StateAfter = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
        initial[1].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        initial[1].Transition.pResource = output_buffer_.Get();
        initial[1].Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        initial[1].Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
        initial[1].Transition.StateAfter = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
        command_list_->ResourceBarrier(2, initial);

        command_list_->SetComputeRootSignature(root_signature_.Get());
        command_list_->SetComputeRootConstantBufferView(0, constants_buffer_->GetGPUVirtualAddress());
        ID3D12DescriptorHeap* heaps[] = {descriptor_heap_.Get()};
        command_list_->SetDescriptorHeaps(1, heaps);
        command_list_->SetComputeRootDescriptorTable(1,
            descriptor_heap_->GetGPUDescriptorHandleForHeapStart());
        command_list_->Dispatch((count + 255u) / 256u, 1, 1);

        D3D12_RESOURCE_BARRIER output_uav{};
        output_uav.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
        output_uav.UAV.pResource = output_buffer_.Get();
        command_list_->ResourceBarrier(1, &output_uav);

        D3D12_RESOURCE_BARRIER to_readback{};
        to_readback.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        to_readback.Transition.pResource = output_buffer_.Get();
        to_readback.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        to_readback.Transition.StateBefore = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
        to_readback.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
        command_list_->ResourceBarrier(1, &to_readback);
        command_list_->CopyBufferRegion(readback_buffer_.Get(), 0, output_buffer_.Get(), 0, bytes);

        D3D12_RESOURCE_BARRIER reset[2]{};
        reset[0].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        reset[0].Transition.pResource = body_buffer_.Get();
        reset[0].Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        reset[0].Transition.StateBefore = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
        reset[0].Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
        reset[1].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        reset[1].Transition.pResource = output_buffer_.Get();
        reset[1].Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        reset[1].Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
        reset[1].Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
        command_list_->ResourceBarrier(2, reset);

        hr = command_list_->Close();
        if (FAILED(hr)) return hr;
        ID3D12CommandList* lists[] = {command_list_.Get()};
        queue_->ExecuteCommandLists(1, lists);
        const UINT64 signal_value = ++fence_value_;
        hr = queue_->Signal(fence_.Get(), signal_value);
        if (FAILED(hr)) return hr;
        hr = WaitForGpu();
        if (FAILED(hr)) return hr;

        std::memcpy(snapshot.data(), mapped_readback_, snapshot.size() * sizeof(PhysicsGpuBody));
        registry.ApplyGpuBodySnapshot(snapshot.data(), count);
        return S_OK;
    } catch (...) {
        return E_OUTOFMEMORY;
    }
}

HRESULT DX12ComputePhysicsBackend::WaitForGpu() noexcept {
    if (!queue_ || !fence_ || !fence_event_) return E_UNEXPECTED;
    if (fence_->GetCompletedValue() >= fence_value_) return S_OK;
    HRESULT hr = fence_->SetEventOnCompletion(fence_value_, fence_event_);
    if (FAILED(hr)) return hr;
    return WaitForSingleObject(fence_event_, INFINITE) == WAIT_OBJECT_0 ? S_OK : E_FAIL;
}

void DX12ComputePhysicsBackend::Shutdown() noexcept {
    if (queue_ && fence_ && fence_event_) (void)WaitForGpu();
    if (mapped_constants_ && constants_buffer_) constants_buffer_->Unmap(0, nullptr);
    if (mapped_upload_ && upload_buffer_) upload_buffer_->Unmap(0, nullptr);
    if (mapped_readback_ && readback_buffer_) readback_buffer_->Unmap(0, nullptr);
    mapped_constants_ = nullptr;
    mapped_upload_ = nullptr;
    mapped_readback_ = nullptr;
    capacity_ = 0;
    fence_value_ = 0;
    body_buffer_.Reset();
    output_buffer_.Reset();
    upload_buffer_.Reset();
    readback_buffer_.Reset();
    constants_buffer_.Reset();
    descriptor_heap_.Reset();
    pipeline_.Reset();
    root_signature_.Reset();
    command_list_.Reset();
    allocator_.Reset();
    fence_.Reset();
    queue_.Reset();
    device_.Reset();
    if (fence_event_) CloseHandle(fence_event_);
    fence_event_ = nullptr;
}

} // namespace XWe::Physics

#include "XWe/Physics/DX12ComputePhysicsBackend.hpp"

#include <d3d12.h>
#include <d3dcompiler.h>
#include <wrl/client.h>

#include <algorithm>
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
    heap.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
    heap.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
    heap.CreationNodeMask = 1;
    heap.VisibleNodeMask = 1;

    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Alignment = 0;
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

DX12ComputePhysicsBackend::~DX12ComputePhysicsBackend() {
    Shutdown();
}

HRESULT DX12ComputePhysicsBackend::Initialize(
    ID3D12Device* device, const std::filesystem::path& compiled_shader) noexcept {
    if (!device) return E_INVALIDARG;
    Shutdown();

    try {
        device_ = device;
        D3D12_COMMAND_QUEUE_DESC queue_desc{};
        queue_desc.Type = D3D12_COMMAND_LIST_TYPE_COMPUTE;
        queue_desc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
        HRESULT hr = device_->CreateCommandQueue(&queue_desc, IID_PPV_ARGS(&queue_));
        if (FAILED(hr)) { Shutdown(); return hr; }

        D3D12_DESCRIPTOR_HEAP_DESC heap_desc{};
        heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        heap_desc.NumDescriptors = 1;
        heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        hr = device_->CreateDescriptorHeap(&heap_desc, IID_PPV_ARGS(&descriptor_heap_));
        if (FAILED(hr)) { Shutdown(); return hr; }

        D3D12_DESCRIPTOR_RANGE range{};
        range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
        range.NumDescriptors = 1;
        range.BaseShaderRegister = 0;
        range.RegisterSpace = 0;
        range.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

        D3D12_ROOT_PARAMETER params[2]{};
        params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
        params[0].Descriptor.ShaderRegister = 0;
        params[0].Descriptor.RegisterSpace = 0;
        params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        params[1].DescriptorTable.NumDescriptorRanges = 1;
        params[1].DescriptorTable.pDescriptorRanges = &range;
        params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

        D3D12_ROOT_SIGNATURE_DESC root_desc{};
        root_desc.NumParameters = 2;
        root_desc.pParameters = params;
        root_desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;
        ComPtr<ID3DBlob> serialized;
        ComPtr<ID3DBlob> errors;
        hr = D3D12SerializeRootSignature(&root_desc, D3D_ROOT_SIGNATURE_VERSION_1,
            &serialized, &errors);
        if (FAILED(hr)) { Shutdown(); return hr; }
        hr = device_->CreateRootSignature(0, serialized->GetBufferPointer(),
            serialized->GetBufferSize(), IID_PPV_ARGS(&root_signature_));
        if (FAILED(hr)) { Shutdown(); return hr; }

        std::ifstream file(compiled_shader, std::ios::binary | std::ios::ate);
        if (!file) { Shutdown(); return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND); }
        const auto end = file.tellg();
        if (end <= 0) { Shutdown(); return E_FAIL; }
        std::vector<char> bytecode(static_cast<std::size_t>(end));
        file.seekg(0);
        file.read(bytecode.data(), static_cast<std::streamsize>(bytecode.size()));
        if (!file) { Shutdown(); return E_FAIL; }

        D3D12_COMPUTE_PIPELINE_STATE_DESC pso_desc{};
        pso_desc.pRootSignature = root_signature_.Get();
        pso_desc.CS.pShaderBytecode = bytecode.data();
        pso_desc.CS.BytecodeLength = bytecode.size();
        hr = device_->CreateComputePipelineState(&pso_desc, IID_PPV_ARGS(&pipeline_));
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

        hr = CreateBuffer(device_.Get(), D3D12_HEAP_TYPE_UPLOAD,
            D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_GENERIC_READ,
            256, &constants_buffer_);
        if (FAILED(hr)) { Shutdown(); return hr; }
        void* constants_ptr = nullptr;
        D3D12_RANGE no_read{0, 0};
        hr = constants_buffer_->Map(0, &no_read, &constants_ptr);
        if (FAILED(hr)) { Shutdown(); return hr; }
        mapped_constants_ = static_cast<Constants*>(constants_ptr);

        // Validate the public GPU ABI at compile time; the HLSL BodyState is 32 bytes.
        static_assert(sizeof(PhysicsGpuBody) == 32);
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

    if (mapped_upload_ && upload_buffer_) {
        upload_buffer_->Unmap(0, nullptr);
        mapped_upload_ = nullptr;
    }
    if (mapped_readback_ && readback_buffer_) {
        readback_buffer_->Unmap(0, nullptr);
        mapped_readback_ = nullptr;
    }
    body_buffer_.Reset();
    upload_buffer_.Reset();
    readback_buffer_.Reset();

    std::uint32_t new_capacity = std::max(64u, capacity_);
    while (new_capacity < required) {
        if (new_capacity > (std::numeric_limits<std::uint32_t>::max)() / 2) {
            new_capacity = required;
            break;
        }
        new_capacity *= 2;
    }
    const UINT64 bytes = static_cast<UINT64>(new_capacity) * sizeof(PhysicsGpuBody);
    hr = CreateBuffer(device_.Get(), D3D12_HEAP_TYPE_DEFAULT,
        D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_DEST,
        bytes, &body_buffer_);
    if (FAILED(hr)) return hr;
    hr = CreateBuffer(device_.Get(), D3D12_HEAP_TYPE_UPLOAD,
        D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_GENERIC_READ,
        bytes, &upload_buffer_);
    if (FAILED(hr)) return hr;
    hr = CreateBuffer(device_.Get(), D3D12_HEAP_TYPE_READBACK,
        D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST,
        bytes, &readback_buffer_);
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

    D3D12_UNORDERED_ACCESS_VIEW_DESC uav{};
    uav.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    uav.Format = DXGI_FORMAT_UNKNOWN;
    uav.Buffer.NumElements = new_capacity;
    uav.Buffer.StructureByteStride = sizeof(PhysicsGpuBody);
    device_->CreateUnorderedAccessView(body_buffer_.Get(), nullptr, &uav,
        descriptor_heap_->GetCPUDescriptorHandleForHeapStart());
    capacity_ = new_capacity;
    return S_OK;
}

HRESULT DX12ComputePhysicsBackend::Step(
    PhysicsObjectRegistry& registry, float delta_seconds, Gameplay::Vec3 gravity) noexcept {
    if (!IsInitialized() || !mapped_constants_ || delta_seconds <= 0.0f)
        return E_INVALIDARG;
    try {
        auto snapshot = registry.BuildGpuBodySnapshot();
        if (snapshot.empty()) return S_OK;
        if (snapshot.size() > (std::numeric_limits<std::uint32_t>::max)()) return E_INVALIDARG;
        const auto count = static_cast<std::uint32_t>(snapshot.size());
        HRESULT hr = EnsureCapacity(count);
        if (FAILED(hr)) return hr;
        hr = WaitForGpu();
        if (FAILED(hr)) return hr;

        std::memcpy(mapped_upload_, snapshot.data(), snapshot.size() * sizeof(PhysicsGpuBody));
        mapped_constants_->delta_seconds = delta_seconds;
        mapped_constants_->gravity[0] = gravity.x;
        mapped_constants_->gravity[1] = gravity.y;
        mapped_constants_->gravity[2] = gravity.z;
        mapped_constants_->body_count = count;
        mapped_constants_->padding[0] = mapped_constants_->padding[1] =
            mapped_constants_->padding[2] = 0;

        hr = allocator_->Reset();
        if (FAILED(hr)) return hr;
        hr = command_list_->Reset(allocator_.Get(), pipeline_.Get());
        if (FAILED(hr)) return hr;
        command_list_->CopyBufferRegion(body_buffer_.Get(), 0, upload_buffer_.Get(),
            0, static_cast<UINT64>(count) * sizeof(PhysicsGpuBody));

        D3D12_RESOURCE_BARRIER to_uav{};
        to_uav.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        to_uav.Transition.pResource = body_buffer_.Get();
        to_uav.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        to_uav.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
        to_uav.Transition.StateAfter = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
        command_list_->ResourceBarrier(1, &to_uav);

        command_list_->SetComputeRootSignature(root_signature_.Get());
        command_list_->SetComputeRootConstantBufferView(0, constants_buffer_->GetGPUVirtualAddress());
        command_list_->SetDescriptorHeaps(1, descriptor_heap_.GetAddressOf());
        command_list_->SetComputeRootDescriptorTable(1,
            descriptor_heap_->GetGPUDescriptorHandleForHeapStart());
        command_list_->Dispatch((count + 255u) / 256u, 1, 1);

        D3D12_RESOURCE_BARRIER uav_barrier{};
        uav_barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
        uav_barrier.UAV.pResource = body_buffer_.Get();
        command_list_->ResourceBarrier(1, &uav_barrier);

        D3D12_RESOURCE_BARRIER to_copy{};
        to_copy.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        to_copy.Transition.pResource = body_buffer_.Get();
        to_copy.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        to_copy.Transition.StateBefore = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
        to_copy.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
        command_list_->ResourceBarrier(1, &to_copy);
        command_list_->CopyBufferRegion(readback_buffer_.Get(), 0, body_buffer_.Get(),
            0, static_cast<UINT64>(count) * sizeof(PhysicsGpuBody));

        D3D12_RESOURCE_BARRIER back_to_copy_dest{};
        back_to_copy_dest.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        back_to_copy_dest.Transition.pResource = body_buffer_.Get();
        back_to_copy_dest.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        back_to_copy_dest.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
        back_to_copy_dest.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
        command_list_->ResourceBarrier(1, &back_to_copy_dest);

        hr = command_list_->Close();
        if (FAILED(hr)) return hr;
        ID3D12CommandList* lists[] = {command_list_.Get()};
        queue_->ExecuteCommandLists(1, lists);
        const UINT64 next = ++fence_value_;
        hr = queue_->Signal(fence_.Get(), next);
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

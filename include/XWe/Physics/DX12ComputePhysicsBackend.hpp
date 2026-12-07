#pragma once

#include "XWe/Physics/PhysicsObjectRegistry.hpp"

#include <Windows.h>
#include <d3d12.h>
#include <wrl/client.h>

#include <cstdint>
#include <filesystem>

namespace XWe::Physics {

class DX12ComputePhysicsBackend final {
public:
    DX12ComputePhysicsBackend() = default;
    ~DX12ComputePhysicsBackend();

    DX12ComputePhysicsBackend(const DX12ComputePhysicsBackend&) = delete;
    DX12ComputePhysicsBackend& operator=(const DX12ComputePhysicsBackend&) = delete;

    [[nodiscard]] HRESULT Initialize(
        ID3D12Device* device, const std::filesystem::path& compiled_shader) noexcept;
    [[nodiscard]] HRESULT Step(
        PhysicsObjectRegistry& registry, float delta_seconds,
        Gameplay::Vec3 gravity = {0.0f, -9.81f, 0.0f}) noexcept;
    void Shutdown() noexcept;
    [[nodiscard]] bool IsInitialized() const noexcept { return device_ != nullptr && pipeline_ != nullptr; }
    [[nodiscard]] std::uint32_t Capacity() const noexcept { return capacity_; }

private:
    struct Constants final {
        float delta_seconds = 0.0f;
        float gravity[3]{};
        std::uint32_t body_count = 0;
        std::uint32_t padding[3]{};
    };

    HRESULT EnsureCapacity(std::uint32_t required) noexcept;
    HRESULT WaitForGpu() noexcept;

    Microsoft::WRL::ComPtr<ID3D12Device> device_;
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue_;
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> allocator_;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> command_list_;
    Microsoft::WRL::ComPtr<ID3D12Fence> fence_;
    HANDLE fence_event_ = nullptr;
    UINT64 fence_value_ = 0;

    Microsoft::WRL::ComPtr<ID3D12RootSignature> root_signature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipeline_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> descriptor_heap_;
    Microsoft::WRL::ComPtr<ID3D12Resource> body_buffer_;\n    Microsoft::WRL::ComPtr<ID3D12Resource> output_buffer_;
    Microsoft::WRL::ComPtr<ID3D12Resource> upload_buffer_;
    Microsoft::WRL::ComPtr<ID3D12Resource> readback_buffer_;
    Microsoft::WRL::ComPtr<ID3D12Resource> constants_buffer_;
    PhysicsGpuBody* mapped_upload_ = nullptr;
    PhysicsGpuBody* mapped_readback_ = nullptr;
    Constants* mapped_constants_ = nullptr;
    std::uint32_t capacity_ = 0;
};

} // namespace XWe::Physics

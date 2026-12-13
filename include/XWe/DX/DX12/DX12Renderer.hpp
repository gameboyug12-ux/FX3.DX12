#pragma once
#ifdef _WIN32
#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <vector>
#include <cstdint>
#include "XWe/Mesh/Mesh.hpp"

namespace XWe::DX::DX12 {

class DX12Mesh final {
public:
    HRESULT Create(ID3D12Device* device, ID3D12GraphicsCommandList* upload_list,
                   const Mesh::MeshData& data) noexcept;
    void Reset() noexcept { vertex_buffer_.Reset(); index_buffer_.Reset(); upload_resources_.clear(); vertex_view_={}; index_view_={}; index_count_=0; }
    [[nodiscard]] D3D12_VERTEX_BUFFER_VIEW VertexView() const noexcept { return vertex_view_; }
    [[nodiscard]] D3D12_INDEX_BUFFER_VIEW IndexView() const noexcept { return index_view_; }
    [[nodiscard]] UINT IndexCount() const noexcept { return index_count_; }
    [[nodiscard]] bool IsReady() const noexcept { return vertex_buffer_&&index_buffer_&&index_count_>0; }
private:
    HRESULT UploadBuffer(ID3D12Device* device, ID3D12GraphicsCommandList* list,
        const void* data, UINT64 bytes, Microsoft::WRL::ComPtr<ID3D12Resource>& output,
        D3D12_RESOURCE_STATES final_state) noexcept;
    Microsoft::WRL::ComPtr<ID3D12Resource> vertex_buffer_,index_buffer_;
    std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> upload_resources_;
    D3D12_VERTEX_BUFFER_VIEW vertex_view_{};
    D3D12_INDEX_BUFFER_VIEW index_view_{};
    UINT index_count_=0;
};

class DX12Renderer final {
public:
    static constexpr UINT BufferCount=2;
    HRESULT Initialize(HWND window, UINT width, UINT height,
        DXGI_FORMAT color_format=DXGI_FORMAT_R8G8B8A8_UNORM,
        bool enable_debug_layer=false) noexcept;
    void Shutdown() noexcept;
    HRESULT Resize(UINT width,UINT height) noexcept;
    HRESULT BeginFrame(const float clear_color[4]) noexcept;
    HRESULT Draw(const DX12Mesh& mesh) noexcept;
    HRESULT EndFrame(bool vsync=true) noexcept;
    void SetDrawColor(float r,float g,float b,float a=1.0f) noexcept;
    [[nodiscard]] ID3D12Device* Device()const noexcept{return device_.Get();}
    [[nodiscard]] ID3D12GraphicsCommandList* CommandList()const noexcept{return command_list_.Get();}
    [[nodiscard]] ID3D12CommandQueue* CommandQueue()const noexcept{return queue_.Get();}
    [[nodiscard]] bool IsInitialized()const noexcept{return device_&&swapchain_&&command_list_;}
private:
    HRESULT CreateSizeResources(UINT width,UINT height) noexcept;
    HRESULT CreatePipeline() noexcept;
    HRESULT WaitForGpu() noexcept;
    HRESULT MoveToNextFrame() noexcept;
    HWND window_=nullptr;
    UINT width_=0,height_=0,frame_index_=0,rtv_increment_=0;
    DXGI_FORMAT color_format_=DXGI_FORMAT_R8G8B8A8_UNORM;
    Microsoft::WRL::ComPtr<IDXGIFactory6> factory_;
    Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter_;
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue_;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> root_signature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipeline_state_;
    float draw_color_[4]{0.82f,0.86f,0.92f,1.0f};
    Microsoft::WRL::ComPtr<IDXGISwapChain3> swapchain_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtv_heap_,dsv_heap_;
    Microsoft::WRL::ComPtr<ID3D12Resource> backbuffers_[BufferCount],depth_;
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> allocators_[BufferCount];
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> command_list_;
    Microsoft::WRL::ComPtr<ID3D12Fence> fence_;
    UINT64 fence_values_[BufferCount]{};
    HANDLE fence_event_=nullptr;
};

} // namespace XWe::DX::DX12
#endif

#pragma once
#include <Windows.h>
#include <d3d12.h>
#include <wrl/client.h>
#include <cstdint>

namespace XWe::DX::DX12 {

// Builds a conservative depth pyramid. Caller owns depth SRV descriptor and
// transitions the input depth resource to NON_PIXEL_SHADER_RESOURCE before Build.
class DX12HZBBuilder final {
public:
    HRESULT Initialize(ID3D12Device* device, UINT width, UINT height,
                      const void* computeDxil, SIZE_T dxilBytes) noexcept;
    HRESULT Build(ID3D12GraphicsCommandList* commandList,
                 ID3D12Resource* depthResource,
                 D3D12_CPU_DESCRIPTOR_HANDLE depthSrv,
                 bool reverseZ) noexcept;
    ID3D12Resource* Pyramid() const noexcept { return pyramid_.Get(); }
    UINT MipCount() const noexcept { return mip_count_; }
    void Shutdown() noexcept;
private:
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
    Microsoft::WRL::ComPtr<ID3D12Resource> pyramid_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> descriptors_;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> root_signature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipeline_;
    UINT width_=0, height_=0, mip_count_=0, descriptor_increment_=0;
};
}

#pragma once
#ifdef _WIN32
#include <Windows.h>
#include <d3d12.h>
#include <wrl/client.h>
#include <cstdint>

namespace XWe::DX::DX12 {
// CPU layout matching the HLSL StructuredBuffer<GBufferPixel>; one record per pixel.
struct alignas(16) GBufferPixel final {
    float albedo[3]; std::uint32_t material_index;
    float normal_oct[2]; float roughness; float metallic;
    float emissive[3]; float ambient_occlusion;
};
static_assert(sizeof(GBufferPixel)==48);

class DX12DeferredGBuffer final {
public:
    HRESULT Create(ID3D12Device* device,UINT width,UINT height) noexcept;
    HRESULT CreateUAV(ID3D12Device* device,D3D12_CPU_DESCRIPTOR_HANDLE handle) const noexcept;
    HRESULT CreateSRV(ID3D12Device* device,D3D12_CPU_DESCRIPTOR_HANDLE handle) const noexcept;
    HRESULT Transition(ID3D12GraphicsCommandList* list,D3D12_RESOURCE_STATES before,
        D3D12_RESOURCE_STATES after) const noexcept;
    ID3D12Resource* Resource() const noexcept { return buffer_.Get(); }
    UINT Width() const noexcept { return width_; }
    UINT Height() const noexcept { return height_; }
    UINT64 ByteSize() const noexcept { return byte_size_; }
    void Reset() noexcept { buffer_.Reset(); width_=height_=0; byte_size_=0; }
private:
    Microsoft::WRL::ComPtr<ID3D12Resource> buffer_;
    UINT width_=0,height_=0;
    UINT64 byte_size_=0;
};
}
#endif

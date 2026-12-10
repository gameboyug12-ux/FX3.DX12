#pragma once
#if defined(_WIN32)
#include <Windows.h>
#include <d3d12.h>
#include <wrl/client.h>
#include <cstdint>
namespace XWe::DX::DX12 {
class DX12CutscenePresenter final {
public:
 HRESULT Initialize(ID3D12Device* device,DXGI_FORMAT format=DXGI_FORMAT_R8G8B8A8_UNORM) noexcept;
 HRESULT CreateUploadTexture(uint32_t width,uint32_t height) noexcept;
 HRESULT UploadRGBA(const uint8_t* pixels,uint32_t width,uint32_t height,uint32_t stride) noexcept;
 HRESULT RecordPresent(ID3D12GraphicsCommandList* list,D3D12_GPU_DESCRIPTOR_HANDLE texture_srv,
                      D3D12_CPU_DESCRIPTOR_HANDLE target,uint32_t target_width,uint32_t target_height) noexcept;
 ID3D12Resource* VideoTexture() const noexcept{return texture_.Get();}
 uint32_t Width() const noexcept{return width_;}uint32_t Height() const noexcept{return height_;}
 void Shutdown() noexcept;
private:
 Microsoft::WRL::ComPtr<ID3D12Device> device_;
 Microsoft::WRL::ComPtr<ID3D12Resource> texture_,upload_;
 DXGI_FORMAT format_=DXGI_FORMAT_R8G8B8A8_UNORM;
 uint32_t width_=0,height_=0;\n bool shader_read_state_=false;
};
}
#endif

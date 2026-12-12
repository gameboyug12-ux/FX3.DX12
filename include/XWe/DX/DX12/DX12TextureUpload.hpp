#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include <vector>
#include "XWe/Assets/PngImageLoader.hpp"
namespace XWe::DX::DX12 {
// Records texture copy commands; caller must submit the list and fence before releasing upload resources.
// The returned upload buffer is kept alive by the caller until that fence completes.
class DX12TextureUpload final {
public:
 static HRESULT RGBA8MipChain(ID3D12Device* device,ID3D12GraphicsCommandList* list,
  const std::vector<XWe::Assets::ImageRGBA>& mips,
  Microsoft::WRL::ComPtr<ID3D12Resource>& texture,
  Microsoft::WRL::ComPtr<ID3D12Resource>& upload) noexcept;
};
}

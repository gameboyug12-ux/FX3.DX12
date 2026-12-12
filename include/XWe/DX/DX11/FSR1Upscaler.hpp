#pragma once
#if defined(_WIN32)
#include <d3d11.h>
#include <wrl/client.h>
#include <cstdint>
namespace XWe::DX::DX11 {
/* FSR1-style spatial upscaler (EASU/RCAS-inspired compact implementation).
   Pure D3D11 pixel-shader path; no Tensor cores or ML inference required. */
enum class FSR1Filter : uint32_t { EASU=0, Bilinear=1 };
class FSR1Upscaler final {
public:
 HRESULT Initialize(ID3D11Device* device) noexcept;
 HRESULT CreateOutput(uint32_t width,uint32_t height,DXGI_FORMAT format=DXGI_FORMAT_R8G8B8A8_UNORM) noexcept;
 HRESULT Upscale(ID3D11DeviceContext* context,ID3D11ShaderResourceView* input,
                 uint32_t input_width,uint32_t input_height,FSR1Filter filter=FSR1Filter::EASU,
                 float sharpness=0.2f) noexcept;
 void Shutdown() noexcept;
 ID3D11Texture2D* OutputTexture() const noexcept{return output_.Get();}
 ID3D11ShaderResourceView* OutputSRV() const noexcept{return output_srv_.Get();}
 ID3D11RenderTargetView* OutputRTV() const noexcept{return output_rtv_.Get();}
 uint32_t Width() const noexcept{return width_;}
 uint32_t Height() const noexcept{return height_;}
private:
 Microsoft::WRL::ComPtr<ID3D11Device> device_;
 Microsoft::WRL::ComPtr<ID3D11VertexShader> vs_;
 Microsoft::WRL::ComPtr<ID3D11PixelShader> easu_ps_,bilinear_ps_;
 Microsoft::WRL::ComPtr<ID3D11Buffer> constants_;
 Microsoft::WRL::ComPtr<ID3D11SamplerState> sampler_;
 Microsoft::WRL::ComPtr<ID3D11RasterizerState> raster_;
 Microsoft::WRL::ComPtr<ID3D11BlendState> blend_;
 Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depth_;
 Microsoft::WRL::ComPtr<ID3D11Texture2D> output_;
 Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> output_srv_;
 Microsoft::WRL::ComPtr<ID3D11RenderTargetView> output_rtv_;
 uint32_t width_=0,height_=0;
};
}
#endif

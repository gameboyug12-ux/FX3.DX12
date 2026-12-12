#pragma once
#if defined(_WIN32)
#include <Windows.h>
#include <d3d11.h>
#include <wrl/client.h>
#include <cstdint>
#include <string>
#include <vector>
namespace XWe::DX::DX11 {
/* Lightweight real-time cutscene player: decoded frames are uploaded to a
   D3D11 texture and presented as a fullscreen pass. Decoder is caller-supplied
   (e.g. Media Foundation); this class deliberately does not bundle codecs. */
struct CutsceneFrame {
 const uint8_t* pixels=nullptr; // tightly packed RGBA8
 uint32_t width=0,height=0,stride=0;
};
class DX11CutscenePlayer final {
public:
 HRESULT Initialize(ID3D11Device* device) noexcept;
 HRESULT CreateVideoSurface(uint32_t width,uint32_t height) noexcept;
 HRESULT UploadFrame(ID3D11DeviceContext* context,const CutsceneFrame& frame) noexcept;
 HRESULT Render(ID3D11DeviceContext* context,ID3D11RenderTargetView* target,
                uint32_t target_width,uint32_t target_height) noexcept;
 void SetPlaybackTime(double seconds) noexcept { playback_time_=seconds; }
 double PlaybackTime() const noexcept { return playback_time_; }
 ID3D11ShaderResourceView* FrameSRV() const noexcept { return frame_srv_.Get(); }
 void Shutdown() noexcept;
private:
 Microsoft::WRL::ComPtr<ID3D11Device> device_;
 Microsoft::WRL::ComPtr<ID3D11Texture2D> frame_texture_;
 Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> frame_srv_;
 Microsoft::WRL::ComPtr<ID3D11VertexShader> vs_;
 Microsoft::WRL::ComPtr<ID3D11PixelShader> ps_;
 Microsoft::WRL::ComPtr<ID3D11SamplerState> sampler_;
 Microsoft::WRL::ComPtr<ID3D11RasterizerState> raster_;
 Microsoft::WRL::ComPtr<ID3D11BlendState> blend_;
 uint32_t video_width_=0,video_height_=0;
 double playback_time_=0;
};
}
#endif

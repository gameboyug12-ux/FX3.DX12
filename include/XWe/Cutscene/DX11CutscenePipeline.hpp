#pragma once
#include "XWe/Cutscene/CutsceneTypes.hpp"
#include "XWe/DX/DX11/DX11CutscenePlayer.hpp"
#include <memory>
#if defined(_WIN32)
#include <d3d11.h>
namespace XWe::Cutscene {
class DX11CutscenePipeline final {
public:
 HRESULT Initialize(ID3D11Device* device) noexcept { return player_.Initialize(device); }
 HRESULT PresentFrame(ID3D11DeviceContext* context,const VideoFrame& f,ID3D11RenderTargetView* target,uint32_t tw,uint32_t th) noexcept {
  DX::DX11::CutsceneFrame frame{f.data,f.width,f.height,f.stride};
  HRESULT hr=player_.UploadFrame(context,frame);if(FAILED(hr))return hr;
  return player_.Render(context,target,tw,th);
 }
 DX::DX11::DX11CutscenePlayer& Presenter() noexcept{return player_;}
 void Shutdown() noexcept{player_.Shutdown();}
private: DX::DX11::DX11CutscenePlayer player_;
};
}
#endif

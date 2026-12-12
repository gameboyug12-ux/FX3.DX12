#pragma once
#ifdef _WIN32
#include <Windows.h>
#include "XWe/DX/DX12/DX12Renderer.hpp"
#include "XWe/Animation/XWeCharacterSimulation.hpp""
namespace XWe::Game0 {
class Game final {
public:
    HRESULT Initialize(HWND window, UINT width, UINT height) noexcept;
    void Shutdown() noexcept;
    HRESULT Tick() noexcept;
    HRESULT Resize(UINT width, UINT height) noexcept;
    [[nodiscard]] bool IsReady() const noexcept { return renderer_.IsInitialized(); }
private:
    DX::DX12::DX12Renderer renderer_;
    Animation::XWeCharacterSimulation simulation_;
    float clear_color_[4]{0.018f, 0.025f, 0.045f, 1.0f};
};
}
#endif

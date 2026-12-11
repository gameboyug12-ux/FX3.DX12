#ifdef _WIN32
#include "Game.hpp"
#include <chrono>
namespace XWe::Game0 {
HRESULT Game::Initialize(HWND window, UINT width, UINT height) noexcept {
#ifdef _DEBUG
    constexpr bool debug_layer = true;
#else
    constexpr bool debug_layer = false;
#endif
    return renderer_.Initialize(window, width, height, DXGI_FORMAT_R8G8B8A8_UNORM, debug_layer);
}
void Game::Shutdown() noexcept { renderer_.Shutdown(); }
HRESULT Game::Tick() noexcept {
    static auto previous = std::chrono::steady_clock::now();
    const auto now = std::chrono::steady_clock::now();
    const float elapsed = std::chrono::duration<float>(now - previous).count();
    previous = now;
    simulation_.Tick(elapsed);
    HRESULT hr = renderer_.BeginFrame(clear_color_);
    if (SUCCEEDED(hr)) hr = renderer_.EndFrame(true);
    return hr;
}
HRESULT Game::Resize(UINT width, UINT height) noexcept {
    if (width == 0 || height == 0) return S_FALSE;
    return renderer_.Resize(width, height);
}
}
#endif

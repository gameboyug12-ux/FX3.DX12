#pragma once

// XWe native game-facing umbrella header.
// Include this from a game's main.cpp to access the public engine SDK and
// renderer/cutscene building blocks. The renderer APIs remain explicit:
// the game owns its window, frame loop, and DX12 device/queue setup.

#include <XWe/SDK/EngineSDK.hpp>
#include <XWe/Cutscene/CutsceneTypes.hpp>

#if defined(_WIN32)
    #include <XWe/DX/DX11/DX11Renderer.hpp>
    #include <XWe/DX/DX12/DX12Ctx.hpp>
    #include <XWe/DX/DX12/DX12RendererApi.hpp>
    #include <XWe/DX/DX12/DX12CutscenePresenter.hpp>
#endif

namespace XWe {
    inline constexpr unsigned GameSDKVersion = 1;
}

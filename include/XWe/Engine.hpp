#pragma once

#include <Windows.h>
#include <memory>
#include <functional>

struct ID3D12Device;

#include "XWe/ModuleApi.h"
#include "XWe/Rendering/Upscaling/UpscalingSettings.hpp"
#include "XWe/Input/InputActions.hpp"

namespace XWe {

struct EngineCallbacks final {
    // Called once after the DX12 device and renderer are initialized.
    std::function<void(ID3D12Device*)> on_initialize;
    // Called once per frame before rendering. Delta is seconds; actions contain held/edge state.
    std::function<void(float, const Input::GameplayInputFrame&)> on_update;
    // Called before the renderer/device are torn down.
    std::function<void()> on_shutdown;
};

struct EngineConfig {
    const wchar_t* window_title = L"FX3.DX12";
    unsigned int window_width = 1280;
    unsigned int window_height = 720;
    bool enable_debug_layer = true;
    Rendering::Upscaling::UpscalingConfig upscaling{};
    EngineCallbacks callbacks{};
};

class XWE_DX_API Engine final {
public:
    explicit Engine(const EngineConfig& config);
    ~Engine();

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    int Run(HINSTANCE instance, int show_command);

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace XWe

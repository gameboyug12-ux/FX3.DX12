#pragma once
#include <cstdint>
namespace XWe::Rendering {
// Shared frame policy consumed by every backend's frame graph.
enum class FrameMode : std::uint32_t { SceneAndUI=0, UIOnly=1 };
constexpr bool ShouldRenderScene(FrameMode mode) noexcept { return mode==FrameMode::SceneAndUI; }
constexpr bool ShouldRenderUI(FrameMode) noexcept { return true; }
}

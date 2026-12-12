#pragma once

#include <cstdint>

namespace XWe::Rendering::Profiles {

enum class Upscaler : std::uint8_t { None, FSR3 };
enum class FSR3Quality : std::uint8_t { Quality, Balanced, Performance };
enum class RayTracingQuality : std::uint8_t { Off, Low, Medium, High, Ultra };
enum class OcclusionMode : std::uint8_t { Disabled, CPU, HZB };

struct FrameGenerationTarget final {
    bool enabled_by_default = false;
    float minimum_base_fps = 30.0f;
    float target_presented_fps = 60.0f;
    bool expose_generated_and_native_fps_separately = true;
};

struct ArcB580_1440pHigh final {
    // Intended compatibility/performance target, not a measured guarantee.
    static constexpr std::uint32_t output_width = 2560;
    static constexpr std::uint32_t output_height = 1440;
    static constexpr std::uint32_t vram_capacity_mb = 12'288;
    static constexpr float native_frame_rate_target = 30.0f;
    static constexpr float native_frame_time_budget_ms = 33.333333f;

    Upscaler upscaler = Upscaler::FSR3;
    FSR3Quality upscaling_quality = FSR3Quality::Quality;
    RayTracingQuality ray_tracing = RayTracingQuality::Medium;
    OcclusionMode occlusion = OcclusionMode::HZB;
    FrameGenerationTarget frame_generation{};

    bool frustum_culling = true;
    bool gpu_driven_indirect_rendering = true;
    bool mesh_lod = true;
    bool hierarchical_lod = true;
    bool vegetation_instancing = true;
    bool async_asset_streaming = true;
    bool virtual_texturing = true;

    // Conservative application-managed budget; drivers/OS still own memory.
    std::uint32_t target_vram_budget_mb = 10'500;
};

} // namespace XWe::Rendering::Profiles

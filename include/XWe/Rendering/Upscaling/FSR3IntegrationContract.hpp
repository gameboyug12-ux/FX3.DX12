#pragma once
#include <cstdint>
namespace XWe::Rendering::Upscaling {
enum class FSR3Mode : std::uint8_t { Off, UpscaleOnly, UpscaleAndFrameGeneration };
enum class FSR3Quality : std::uint8_t { NativeAA, Quality, Balanced, Performance, UltraPerformance };
struct FSR3FrameInputs final {
    // Explicit integration contract; resources are owned by renderer/SDK.
    void* color=nullptr; void* depth=nullptr; void* motion_vectors=nullptr;
    void* reactive_mask=nullptr; void* transparency_and_composition_mask=nullptr;
    void* output=nullptr; void* command_list=nullptr;
    std::uint32_t render_width=0,render_height=0,display_width=0,display_height=0;
    float delta_seconds=0.0f; bool camera_cut=false; bool motion_vectors_are_jittered=true;
};
struct FSR3RuntimeCapabilities final {
    bool sdk_loaded=false,upscaling_context_created=false,frame_generation_supported=false;
    bool motion_vectors_bound=false,depth_bound=false;
    bool IsUpscalingReady()const noexcept{return sdk_loaded&&upscaling_context_created&&motion_vectors_bound&&depth_bound;}
    bool IsFrameGenerationReady()const noexcept{return IsUpscalingReady()&&frame_generation_supported;}
};
// This is an API contract only. It deliberately does not pretend the AMD SDK ABI is present.
}
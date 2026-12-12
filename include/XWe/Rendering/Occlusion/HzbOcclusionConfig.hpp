#pragma once
#include <cstdint>
namespace XWe::Rendering::Occlusion {
struct HzbOcclusionConfig final {
    bool enabled=true;
    bool reverse_z=false;
    bool use_temporal_hysteresis=true;
    std::uint8_t consecutive_visible_frames_to_restore=2;
    std::uint8_t consecutive_occluded_frames_to_cull=2;
    float bounds_expansion_pixels=2.0f;
    std::uint32_t max_indirect_draws=1'000'000;
    // Conservative test contract: uncertain/near-plane-crossing bounds stay visible.
};
enum class VisibilityDecision : std::uint8_t { Visible, Occluded, Uncertain };
struct TemporalVisibility final {
    std::uint8_t occluded_streak=0, visible_streak=0;
    bool currently_visible=true;
    bool Update(VisibilityDecision d,const HzbOcclusionConfig& c) noexcept {
        if(d==VisibilityDecision::Uncertain){occluded_streak=visible_streak=0;currently_visible=true;return true;}
        if(d==VisibilityDecision::Visible){occluded_streak=0;if(visible_streak<255)++visible_streak;
            if(visible_streak>=c.consecutive_visible_frames_to_restore)currently_visible=true;return currently_visible;}
        visible_streak=0;if(occluded_streak<255)++occluded_streak;
        if(occluded_streak>=c.consecutive_occluded_frames_to_cull)currently_visible=false;
        return currently_visible;
    }
};
}
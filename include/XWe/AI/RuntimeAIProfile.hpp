#pragma once
#include <cstdint>
namespace XWe::AI {
struct RuntimeAIProfile final {
    bool enable_behavior_trees=true;
    bool enable_utility_scoring=true;
    bool enable_perception_los=true;
    bool enable_navigation_queries=true;
    bool enable_crowd_lod=true;
    std::uint32_t full_simulation_radius_m=250;
    std::uint32_t reduced_simulation_radius_m=1500;
    std::uint32_t background_simulation_tick_ms=1000;
    std::uint32_t max_full_agents_per_tick=128;
    // Data/config only; no GTA VI proprietary behavior or trained model is included.
};
}
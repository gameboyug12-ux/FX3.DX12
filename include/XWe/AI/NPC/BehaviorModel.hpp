#pragma once
#include <cstdint>
namespace XWe::AI::NPC {
enum class BehaviorState : std::uint8_t { Idle, Observe, Investigate, Navigate, Follow, Flee, Combat, Talk, Work, Sleep };
enum class StimulusType : std::uint8_t { Visual, Audio, Damage, Interaction, Script };
struct Stimulus { StimulusType type{}; float strength=0, distance_m=0; std::uint64_t source_id=0; };
struct NPCProfile {
 float vision_range_m=45.0f, hearing_range_m=22.0f;
 float field_of_view_degrees=110.0f;
 float memory_seconds=20.0f;
 float decision_interval_seconds=0.2f;
 std::uint32_t full_simulation_distance_m=250;
 std::uint32_t low_rate_simulation_distance_m=1500;
 bool use_utility_ai=true, use_behavior_tree=true, use_navigation=true;
};
// Foundation data contract. Game-specific perception, navmesh, BT execution and animation
// adapters must be supplied by the gameplay layer; no autonomous GTA-like AI is implied.
}
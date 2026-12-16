#pragma once

#include "XWe/World/LargeWorldConfig.hpp"

#include <cstdint>

namespace XWe::World {

// Reference profile for a square 5 km x 5 km playable world (25 km^2).
// This is a sizing preset, not a claim that a complete content pipeline or
// production streaming implementation is supplied by the profile itself.
struct World25Km2Profile final {
    static constexpr double WidthMeters = 5'000.0;
    static constexpr double DepthMeters = 5'000.0;
    static constexpr double ChunkSizeMeters = 128.0;
    static constexpr double OriginRebaseThresholdMeters = 2'048.0;
    static constexpr std::uint32_t StreamingRadiusChunks = 3;
    static constexpr std::uint32_t PrefetchRadiusChunks = 5;
    static constexpr std::uint32_t MaxResidentChunks = 256;
    static constexpr std::uint32_t WorkerCount = 4;

    [[nodiscard]] static constexpr LargeWorldConfig MakeConfig() noexcept {
        LargeWorldConfig config{};
        config.world_width_m = WidthMeters;
        config.world_depth_m = DepthMeters;
        config.chunk_size_m = ChunkSizeMeters;
        config.origin_rebase_threshold_m = OriginRebaseThresholdMeters;
        config.streaming_radius_chunks = StreamingRadiusChunks;
        config.prefetch_radius_chunks = PrefetchRadiusChunks;
        config.asynchronous_streaming = true;
        config.persistent_chunk_state = true;
        return config;
    }

    [[nodiscard]] static constexpr std::uint32_t ChunksPerAxis() noexcept {
        return static_cast<std::uint32_t>(
            (WidthMeters + ChunkSizeMeters - 1.0) / ChunkSizeMeters);
    }

    [[nodiscard]] static constexpr std::uint32_t TotalChunks() noexcept {
        return ChunksPerAxis() * ChunksPerAxis();
    }
};

static_assert(World25Km2Profile::ChunksPerAxis() == 40);
static_assert(World25Km2Profile::TotalChunks() == 1'600);

} // namespace XWe::World

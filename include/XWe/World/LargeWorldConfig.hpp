#pragma once

#include <cstdint>

namespace XWe::World {

struct LargeWorldConfig final {
    // User target: 100 km x 150 km = 15,000 square kilometres.
    double world_width_m = 100'000.0;
    double world_depth_m = 150'000.0;
    double chunk_size_m = 1'000.0;
    double origin_rebase_threshold_m = 10'000.0;
    std::uint32_t streaming_radius_chunks = 3;
    std::uint32_t prefetch_radius_chunks = 5;
    bool asynchronous_streaming = true;
    bool persistent_chunk_state = true;

    [[nodiscard]] constexpr std::uint32_t ChunksX() const noexcept {
        return static_cast<std::uint32_t>(world_width_m / chunk_size_m);
    }
    [[nodiscard]] constexpr std::uint32_t ChunksZ() const noexcept {
        return static_cast<std::uint32_t>(world_depth_m / chunk_size_m);
    }
    [[nodiscard]] constexpr std::uint64_t ChunkCount() const noexcept {
        return static_cast<std::uint64_t>(ChunksX()) * ChunksZ();
    }
};

} // namespace XWe::World

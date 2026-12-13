#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace XWe::World {

struct StreamChunk final {
    std::int32_t x = 0;
    std::int32_t z = 0;
    float priority = 0.0f;
};

// Builds a deterministic, distance-prioritized neighborhood around the player.
// radius is in chunks; forwardBias is optional directional prefetch (0..1).
class NeighborhoodPlanner final {
public:
    static std::vector<StreamChunk> Build(double worldX, double worldZ,
        double chunkSizeMeters, std::uint32_t radius, double forwardX = 0.0,
        double forwardZ = 0.0, float forwardBias = 0.25f) {
        if (!(chunkSizeMeters > 0.0) || !std::isfinite(worldX) ||
            !std::isfinite(worldZ) || !std::isfinite(chunkSizeMeters))
            return {};

        const auto cx = static_cast<std::int32_t>(std::floor(worldX / chunkSizeMeters));
        const auto cz = static_cast<std::int32_t>(std::floor(worldZ / chunkSizeMeters));
        const double fl = std::hypot(forwardX, forwardZ);
        if (fl > 1e-9) { forwardX /= fl; forwardZ /= fl; }
        else { forwardX = 0.0; forwardZ = 0.0; forwardBias = 0.0f; }

        std::vector<StreamChunk> out;
        const int r = static_cast<int>(radius);
        out.reserve(static_cast<std::size_t>((2*r+1)*(2*r+1)));
        for (int dz=-r; dz<=r; ++dz) for (int dx=-r; dx<=r; ++dx) {
            const double dist = std::hypot(static_cast<double>(dx), static_cast<double>(dz));
            const double dot = dist > 0.0 ? (dx*forwardX + dz*forwardZ)/dist : 0.0;
            const float priority = static_cast<float>(dist - forwardBias * std::max(0.0, dot));
            out.push_back({cx+dx, cz+dz, priority});
        }
        std::stable_sort(out.begin(), out.end(), [](const auto& a, const auto& b) {
            if (a.priority != b.priority) return a.priority < b.priority;
            if (a.z != b.z) return a.z < b.z;
            return a.x < b.x;
        });
        return out;
    }
};

// Telemetry helper: throughput target is a scheduling goal, not a device guarantee.
struct StreamingTarget final {
    std::uint64_t targetBytesPerSecond = 7'000'000'000ULL;
    std::uint64_t bytesCompleted = 0;
    double elapsedSeconds = 0.0;

    void Record(std::uint64_t bytes, double seconds) noexcept {
        if (seconds > 0.0 && std::isfinite(seconds)) {
            bytesCompleted += bytes;
            elapsedSeconds += seconds;
        }
    }
    [[nodiscard]] double AverageBytesPerSecond() const noexcept {
        return elapsedSeconds > 0.0 ? static_cast<double>(bytesCompleted)/elapsedSeconds : 0.0;
    }
    [[nodiscard]] bool BelowTarget() const noexcept {
        return AverageBytesPerSecond() < static_cast<double>(targetBytesPerSecond);
    }
};

} // namespace XWe::World

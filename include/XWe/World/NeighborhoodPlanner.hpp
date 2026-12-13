#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace XWe::World {

struct StreamChunk final {
    std::int32_t x = 0;
    std::int32_t z = 0;
    float priority = 0.0f;
};

// Bounded deterministic neighborhood planner. radius is capped to avoid accidental
// unbounded allocations from malformed world/config input.
class NeighborhoodPlanner final {
public:
    static constexpr std::uint32_t MaxRadius = 256;

    static std::vector<StreamChunk> Build(double worldX, double worldZ,
        double chunkSizeMeters, std::uint32_t radius, double forwardX = 0.0,
        double forwardZ = 0.0, float forwardBias = 0.25f) {
        if (!(chunkSizeMeters > 0.0) || !std::isfinite(worldX) ||
            !std::isfinite(worldZ) || !std::isfinite(chunkSizeMeters) ||
            radius > MaxRadius || !std::isfinite(forwardX) ||
            !std::isfinite(forwardZ) || !std::isfinite(forwardBias))
            return {};

        const double chunkX = std::floor(worldX / chunkSizeMeters);
        const double chunkZ = std::floor(worldZ / chunkSizeMeters);
        const auto r = static_cast<std::int64_t>(radius);
        const auto minCoord = static_cast<double>(std::numeric_limits<std::int32_t>::min()) + r;
        const auto maxCoord = static_cast<double>(std::numeric_limits<std::int32_t>::max()) - r;
        if (!std::isfinite(chunkX) || !std::isfinite(chunkZ) ||
            chunkX < minCoord || chunkX > maxCoord ||
            chunkZ < minCoord || chunkZ > maxCoord)
            return {};

        const auto cx = static_cast<std::int32_t>(chunkX);
        const auto cz = static_cast<std::int32_t>(chunkZ);
        const double fl = std::hypot(forwardX, forwardZ);
        if (!std::isfinite(fl)) return {};
        if (fl > 1e-9) {
            forwardX /= fl;
            forwardZ /= fl;
        } else {
            forwardX = forwardZ = 0.0;
            forwardBias = 0.0f;
        }
        forwardBias = std::clamp(forwardBias, 0.0f, 1.0f);

        const auto side = static_cast<std::size_t>(2 * r + 1);
        std::vector<StreamChunk> out;
        out.reserve(side * side);
        for (std::int64_t dz = -r; dz <= r; ++dz) {
            for (std::int64_t dx = -r; dx <= r; ++dx) {
                const double dist = std::hypot(static_cast<double>(dx), static_cast<double>(dz));
                const double dot = dist > 0.0
                    ? (static_cast<double>(dx) * forwardX + static_cast<double>(dz) * forwardZ) / dist
                    : 0.0;
                const float priority = static_cast<float>(dist - forwardBias * std::max(0.0, dot));
                out.push_back({static_cast<std::int32_t>(static_cast<std::int64_t>(cx) + dx),
                              static_cast<std::int32_t>(static_cast<std::int64_t>(cz) + dz),
                              priority});
            }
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
        if (!(seconds > 0.0) || !std::isfinite(seconds)) return;
        const auto max = std::numeric_limits<std::uint64_t>::max();
        bytesCompleted = bytes > max - bytesCompleted ? max : bytesCompleted + bytes;
        if (seconds > std::numeric_limits<double>::max() - elapsedSeconds)
            elapsedSeconds = std::numeric_limits<double>::max();
        else
            elapsedSeconds += seconds;
    }
    [[nodiscard]] double AverageBytesPerSecond() const noexcept {
        if (!(elapsedSeconds > 0.0)) return 0.0;
        return static_cast<double>(bytesCompleted) / elapsedSeconds;
    }
    [[nodiscard]] bool BelowTarget() const noexcept {
        return AverageBytesPerSecond() < static_cast<double>(targetBytesPerSecond);
    }
};

} // namespace XWe::World

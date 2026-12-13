#pragma once

#include <cstdint>
#include <functional>
#include <mutex>
#include <condition_variable>
#include <deque>
#include <thread>
#include <unordered_map>
#include <vector>

namespace XWe::World {

struct ChunkCoord final {
    std::int32_t x = 0;
    std::int32_t z = 0;
    friend bool operator==(const ChunkCoord&, const ChunkCoord&) = default;
};
struct ChunkCoordHash final {
    std::size_t operator()(ChunkCoord c) const noexcept {
        const auto a = static_cast<std::uint32_t>(c.x);
        const auto b = static_cast<std::uint32_t>(c.z);
        return (static_cast<std::size_t>(a) << 32U) ^ b;
    }
};
enum class ChunkState : std::uint8_t { Unloaded, Queued, Loading, Loaded, Unloading, Failed };
struct ChunkSnapshot final { ChunkCoord coord{}; ChunkState state = ChunkState::Unloaded; };

// Bounded asynchronous lifecycle coordinator. Callbacks own IO/deserialization and
// must schedule GPU work on the renderer's permitted thread/queue.
class WorldPartition final {
public:
    using LoadCallback = std::function<bool(ChunkCoord)>;
    using UnloadCallback = std::function<void(ChunkCoord)>;

    WorldPartition(LoadCallback load, UnloadCallback unload,
                  std::uint32_t worker_count = 2, std::size_t max_pending_work = 8192);
    ~WorldPartition();
    WorldPartition(const WorldPartition&) = delete;
    WorldPartition& operator=(const WorldPartition&) = delete;

    // Returns false for duplicate/incompatible requests, stopped service or full queue.
    bool RequestLoad(ChunkCoord coord);
    bool RequestUnload(ChunkCoord coord);
    [[nodiscard]] ChunkState GetState(ChunkCoord coord) const;
    [[nodiscard]] std::vector<ChunkSnapshot> Snapshot() const;
    [[nodiscard]] std::size_t PendingWork() const;
    void Stop();

private:
    struct Work { ChunkCoord coord; bool load; };
    void Worker(std::stop_token stop);

    LoadCallback load_;
    UnloadCallback unload_;
    const std::size_t max_pending_work_;
    mutable std::mutex mutex_;
    std::condition_variable_any cv_;
    std::deque<Work> queue_;
    std::unordered_map<ChunkCoord, ChunkState, ChunkCoordHash> states_;
    std::vector<std::jthread> workers_;
    bool stopped_ = false;
};

} // namespace XWe::World

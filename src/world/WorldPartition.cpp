#include "XWe/World/WorldPartition.hpp"

#include <algorithm>

namespace XWe::World {

WorldPartition::WorldPartition(LoadCallback load, UnloadCallback unload, std::uint32_t worker_count)
    : load_(std::move(load)), unload_(std::move(unload)) {
    worker_count = std::max(1U, worker_count);
    workers_.reserve(worker_count);
    for (std::uint32_t i = 0; i < worker_count; ++i)
        workers_.emplace_back([this](std::stop_token stop) { Worker(stop); });
}
WorldPartition::~WorldPartition() { Stop(); }

bool WorldPartition::RequestLoad(ChunkCoord coord) {
    std::lock_guard lock(mutex_);
    if (stopped_) return false;
    auto& state = states_[coord];
    if (state == ChunkState::Queued || state == ChunkState::Loading || state == ChunkState::Loaded)
        return false;
    state = ChunkState::Queued;
    queue_.push_back({coord, true});
    cv_.notify_one();
    return true;
}
bool WorldPartition::RequestUnload(ChunkCoord coord) {
    std::lock_guard lock(mutex_);
    if (stopped_) return false;
    auto it = states_.find(coord);
    if (it == states_.end() || it->second != ChunkState::Loaded) return false;
    it->second = ChunkState::Unloading;
    queue_.push_back({coord, false});
    cv_.notify_one();
    return true;
}
ChunkState WorldPartition::GetState(ChunkCoord coord) const {
    std::lock_guard lock(mutex_);
    auto it = states_.find(coord);
    return it == states_.end() ? ChunkState::Unloaded : it->second;
}
std::vector<ChunkSnapshot> WorldPartition::Snapshot() const {
    std::lock_guard lock(mutex_);
    std::vector<ChunkSnapshot> result;
    result.reserve(states_.size());
    for (const auto& [coord, state] : states_) result.push_back({coord, state});
    return result;
}
void WorldPartition::Stop() {
    {
        std::lock_guard lock(mutex_);
        if (stopped_) return;
        stopped_ = true;
    }
    for (auto& worker : workers_) worker.request_stop();
    cv_.notify_all();
    workers_.clear(); // jthread joins
}
void WorldPartition::Worker(std::stop_token stop) {
    while (!stop.stop_requested()) {
        Work work{};
        {
            std::unique_lock lock(mutex_);
            cv_.wait(lock, stop, [this] { return stopped_ || !queue_.empty(); });
            if (stop.stop_requested() || (stopped_ && queue_.empty())) return;
            if (queue_.empty()) continue;
            work = queue_.front();
            queue_.pop_front();
            if (work.load) states_[work.coord] = ChunkState::Loading;
        }
        bool success = true;
        try {
            if (work.load) success = load_ ? load_(work.coord) : false;
            else if (unload_) unload_(work.coord);
        } catch (...) { success = false; }
        {
            std::lock_guard lock(mutex_);
            states_[work.coord] = work.load
                ? (success ? ChunkState::Loaded : ChunkState::Failed)
                : ChunkState::Unloaded;
        }
    }
}

} // namespace XWe::World

#include "XWe/World/WorldPartition.hpp"

#include <algorithm>
#include <utility>

namespace XWe::World {

WorldPartition::WorldPartition(LoadCallback load, UnloadCallback unload,
                               std::uint32_t worker_count, std::size_t max_pending_work)
    : load_(std::move(load)), unload_(std::move(unload)),
      max_pending_work_(std::max<std::size_t>(1, max_pending_work)) {
    worker_count = std::max(1U, worker_count);
    workers_.reserve(worker_count);
    for (std::uint32_t i = 0; i < worker_count; ++i)
        workers_.emplace_back([this](std::stop_token stop) { Worker(stop); });
}
WorldPartition::~WorldPartition() { Stop(); }

bool WorldPartition::RequestLoad(ChunkCoord coord) {
    std::lock_guard lock(mutex_);
    if (stopped_ || queue_.size() >= max_pending_work_) return false;
    auto it = states_.find(coord);
    if (it != states_.end() &&
        (it->second == ChunkState::Queued || it->second == ChunkState::Loading ||
         it->second == ChunkState::Loaded || it->second == ChunkState::Unloading))
        return false;
    states_[coord] = ChunkState::Queued;
    queue_.push_back({coord, true});
    cv_.notify_one();
    return true;
}
bool WorldPartition::RequestUnload(ChunkCoord coord) {
    std::lock_guard lock(mutex_);
    if (stopped_ || queue_.size() >= max_pending_work_) return false;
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
std::size_t WorldPartition::PendingWork() const {
    std::lock_guard lock(mutex_);
    return queue_.size();
}
void WorldPartition::Stop() {
    {
        std::lock_guard lock(mutex_);
        if (stopped_) return;
        stopped_ = true;
        // Work not yet started is cancelled deterministically. Loaded chunks
        // remain represented as loaded if their queued unload never ran.
        for (const Work& work : queue_) {
            if (work.load) states_.erase(work.coord);
            else states_[work.coord] = ChunkState::Loaded;
        }
        queue_.clear();
    }
    for (auto& worker : workers_) worker.request_stop();
    cv_.notify_all();
    workers_.clear(); // jthread joins active callbacks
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
            if (work.load) states_[work.coord] = success ? ChunkState::Loaded : ChunkState::Failed;
            else states_.erase(work.coord); // do not accumulate every visited world tile
        }
    }
}

} // namespace XWe::World

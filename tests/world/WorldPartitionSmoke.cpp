#include "XWe/World/WorldPartition.hpp"
#include <atomic>
#include <cassert>
#include <chrono>
#include <thread>

using namespace XWe::World;
static bool WaitFor(WorldPartition& p, ChunkCoord c, ChunkState state) {
    for (int i = 0; i < 200 && p.GetState(c) != state; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    return p.GetState(c) == state;
}

int main() {
    std::atomic<int> loaded{0}, unloaded{0};
    WorldPartition partition(
        [&](ChunkCoord) { ++loaded; return true; },
        [&](ChunkCoord) { ++unloaded; }, 1, 1);

    assert(partition.RequestLoad({4,7}));
    assert(!partition.RequestLoad({4,7})); // duplicate
    assert(WaitFor(partition, {4,7}, ChunkState::Loaded));
    assert(loaded == 1);

    assert(partition.RequestUnload({4,7}));
    assert(!partition.RequestLoad({4,7})); // cannot race a queued unload
    assert(WaitFor(partition, {4,7}, ChunkState::Unloaded));
    assert(unloaded == 1);
    assert(partition.Snapshot().empty()); // unloaded coordinates are not retained

    // Queue capacity is bounded and requests fail cleanly rather than growing
    // memory without limit when a streaming producer outruns workers.
    std::atomic<bool> release{false};
    WorldPartition bounded(
        [&](ChunkCoord) {
            while (!release.load()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
            return true;
        }, [](ChunkCoord) {}, 1, 1);
    assert(bounded.RequestLoad({0,0}));
    for (int i = 0; i < 200 && bounded.GetState({0,0}) != ChunkState::Loading; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    assert(bounded.RequestLoad({1,0})); // sole pending slot
    assert(!bounded.RequestLoad({2,0})); // capacity reached
    assert(bounded.PendingWork() == 1);
    release = true;
    assert(WaitFor(bounded, {0,0}, ChunkState::Loaded));
    assert(WaitFor(bounded, {1,0}, ChunkState::Loaded));
    bounded.Stop();
    assert(!bounded.RequestLoad({3,0}));
}

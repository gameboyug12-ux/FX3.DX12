#include "XWe/World/WorldPartition.hpp"
#include <atomic>
#include <cassert>
#include <chrono>
#include <thread>

int main() {
    std::atomic<int> loaded{0},unloaded{0};
    XWe::World::WorldPartition partition(
        [&](XWe::World::ChunkCoord){++loaded;return true;},
        [&](XWe::World::ChunkCoord){++unloaded;},1);
    assert(partition.RequestLoad({4,7}));
    for(int i=0;i<200&&partition.GetState({4,7})!=XWe::World::ChunkState::Loaded;++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    assert(partition.GetState({4,7})==XWe::World::ChunkState::Loaded);
    assert(loaded==1);
    assert(partition.RequestUnload({4,7}));
    for(int i=0;i<200&&partition.GetState({4,7})!=XWe::World::ChunkState::Unloaded;++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    assert(partition.GetState({4,7})==XWe::World::ChunkState::Unloaded);
    assert(unloaded==1);
}

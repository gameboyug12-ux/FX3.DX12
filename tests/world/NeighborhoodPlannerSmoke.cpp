#include "XWe/World/NeighborhoodPlanner.hpp"
#include <cassert>
#include <limits>
using namespace XWe::World;
int main() {
    auto chunks = NeighborhoodPlanner::Build(150.0, -10.0, 100.0, 1);
    assert(chunks.size() == 9);
    assert(chunks.front().x == 1 && chunks.front().z == -1);
    auto directed = NeighborhoodPlanner::Build(0.0, 0.0, 100.0, 1, 1.0, 0.0, 0.5f);
    assert(directed.size() == 9);
    assert(directed[1].x == 1 && directed[1].z == 0);
    // Negative coordinates must use floor, not truncation toward zero.
    auto negative = NeighborhoodPlanner::Build(-1.0, -1.0, 100.0, 0);
    assert(negative.size() == 1 && negative[0].x == -1 && negative[0].z == -1);
    // Reject invalid/non-finite inputs and unbounded work requests.
    assert(NeighborhoodPlanner::Build(0, 0, 0, 2).empty());
    assert(NeighborhoodPlanner::Build(std::numeric_limits<double>::infinity(), 0, 1, 1).empty());
    assert(NeighborhoodPlanner::Build(0, 0, 1, NeighborhoodPlanner::MaxRadius + 1).empty());
    assert(NeighborhoodPlanner::Build(2147483648.0, 0, 1, 0).empty());
    assert(NeighborhoodPlanner::Build(0, 0, 1, 1,
        std::numeric_limits<double>::infinity(), 0, 0.5f).empty());
    StreamingTarget t;
    t.Record(3500000000ULL, 0.5);
    assert(t.AverageBytesPerSecond() == 7000000000.0 && !t.BelowTarget());
    t.Record(1, 1.0);
    assert(t.BelowTarget());
    t.Record(1, std::numeric_limits<double>::quiet_NaN()); // ignored
    assert(t.elapsedSeconds == 1.5);
    t.Record(std::numeric_limits<std::uint64_t>::max(), 1.0);
    t.Record(1, 1.0); // saturates instead of wrapping
    assert(t.bytesCompleted == std::numeric_limits<std::uint64_t>::max());
}

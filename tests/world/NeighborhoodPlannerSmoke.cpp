#include "XWe/World/NeighborhoodPlanner.hpp"
#include <cassert>
using namespace XWe::World;
int main() {
 auto chunks = NeighborhoodPlanner::Build(150.0, -10.0, 100.0, 1);
 assert(chunks.size() == 9);
 assert(chunks.front().x == 1 && chunks.front().z == -1); // containing chunk
 auto directed = NeighborhoodPlanner::Build(0.0, 0.0, 100.0, 1, 1.0, 0.0, 0.5f);
 assert(directed.size() == 9);
 assert(directed[1].x == 1 && directed[1].z == 0); // forward neighbor prioritized
 StreamingTarget t; t.Record(3500000000ULL, 0.5);
 assert(t.AverageBytesPerSecond() == 7000000000.0); assert(!t.BelowTarget());
 t.Record(1, 1.0); assert(t.BelowTarget());
 assert(NeighborhoodPlanner::Build(0, 0, 0, 2).empty());
}

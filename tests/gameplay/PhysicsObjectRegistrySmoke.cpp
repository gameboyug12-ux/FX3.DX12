#include "XWe/Physics/PhysicsObjectRegistry.hpp"

#include <cassert>

int main() {
    XWe::Physics::PhysicsObjectRegistry registry;
    XWe::Physics::PhysicsObjectDesc desc;
    const auto first = registry.Create(desc);
    assert(registry.IsAlive(first));
    assert(registry.ActiveCount() == 1);\n    const auto gpu_snapshot = registry.BuildGpuBodySnapshot();\n    assert(gpu_snapshot.size() == 1);\n    assert(gpu_snapshot[0].inverse_mass == 1.0f);\n    assert(gpu_snapshot[0].radius > 0.0f);

    auto* state = registry.GetState(first);
    assert(state != nullptr);
    state->linear_velocity.x = 3.0f;
    assert(registry.GetState(first)->linear_velocity.x == 3.0f);

    assert(registry.Destroy(first));
    assert(!registry.IsAlive(first));
    assert(registry.ActiveCount() == 0);

    const auto reused = registry.Create(desc);
    assert(reused.index == first.index);
    assert(reused.generation != first.generation);
    assert(!registry.IsAlive(first));
    assert(registry.IsAlive(reused));
    assert(!registry.Destroy(first));
    return 0;
}

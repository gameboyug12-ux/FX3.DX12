#include "XWe/Gameplay/World.hpp"
#include "XWe/Gameplay/Transform.hpp"

#include <cassert>

struct Health {
    int value = 100;
};

int main() {
    XWe::Gameplay::World world;
    const auto first = world.CreateEntity();
    assert(world.IsAlive(first));
    assert(world.EntityCount() == 1);

    auto& health = world.Emplace<Health>(first);
    health.value = 75;
    assert(world.Get<Health>(first)->value == 75);

    world.Emplace<XWe::Gameplay::Transform>(first);
    assert(world.DestroyEntity(first));
    assert(!world.IsAlive(first));
    assert(world.Get<Health>(first) == nullptr);
    assert(!world.DestroyEntity(first));

    const auto reused = world.CreateEntity();
    assert(reused.index == first.index);
    assert(reused.generation != first.generation);
    assert(!world.IsAlive(first));

    world.Emplace<Health>(reused);
    world.Clear();
    assert(world.EntityCount() == 0);
    assert(!world.IsAlive(reused));

    const auto after_clear = world.CreateEntity();
    assert(!world.IsAlive(reused));
    assert(world.IsAlive(after_clear));
    return 0;
}

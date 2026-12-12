#pragma once

#include "XWe/Gameplay/Transform.hpp"

#include <cstdint>

namespace XWe::Physics {

struct Ray final {
    Gameplay::Vec3 origin{};
    Gameplay::Vec3 direction{};
    float max_distance = 1000.0f;
};

struct QueryFilter final {
    std::uint32_t layer_mask = 0xFFFFFFFFu;
    bool include_triggers = false;
};

struct RaycastHit final {
    bool hit = false;
    float distance = 0.0f;
    Gameplay::Vec3 position{};
    Gameplay::Vec3 normal{};
    std::uint64_t object_id = 0;
};

class IPhysicsWorld {
public:
    virtual ~IPhysicsWorld() = default;
    virtual void Step(float fixed_delta_seconds) = 0;
    [[nodiscard]] virtual RaycastHit Raycast(
        const Ray& ray,
        const QueryFilter& filter) const = 0;
};

} // namespace XWe::Physics

#pragma once

#include "XWe/Gameplay/Transform.hpp"
#include "XWe/Gameplay/World.hpp"

#include <cstdint>
#include <vector>

namespace XWe::Physics {

struct PhysicsObjectID final {
    std::uint32_t index = UINT32_MAX;
    std::uint32_t generation = 0;

    [[nodiscard]] bool IsValid() const noexcept {
        return index != UINT32_MAX && generation != 0;
    }

    friend bool operator==(PhysicsObjectID a, PhysicsObjectID b) noexcept {
        return a.index == b.index && a.generation == b.generation;
    }
};

enum class PhysicsShapeType : std::uint32_t {
    Box = 0,
    Sphere = 1,
    Capsule = 2,
    Plane = 3
};

enum class PhysicsMotionType : std::uint32_t {
    Static = 0,
    Dynamic = 1,
    Kinematic = 2
};

struct PhysicsObjectDesc final {
    Gameplay::Transform transform{};
    PhysicsShapeType shape = PhysicsShapeType::Box;
    Gameplay::Vec3 dimensions{0.5f, 0.5f, 0.5f};
    float mass = 1.0f;
    float friction = 0.5f;
    float restitution = 0.0f;
    std::uint32_t collision_layer = 1;
    std::uint32_t collision_mask = 0xFFFFFFFFu;
    PhysicsMotionType motion_type = PhysicsMotionType::Dynamic;
};

struct PhysicsObjectLink final {
    Gameplay::EntityId entity{};
    PhysicsObjectID physics_object{};
};

struct alignas(16) PhysicsGpuBody final {
    float position[3]{};
    float inverse_mass = 0.0f;
    float linear_velocity[3]{};
    float radius = 0.0f;
    float restitution = 0.0f;
    float friction = 0.5f;
    float padding[2]{};
};

struct PhysicsObjectState final {
    Gameplay::Vec3 position{};
    Gameplay::Vec3 linear_velocity{};
    Gameplay::Vec3 angular_velocity{};
};

class XWE_GAMEPLAY_API PhysicsObjectRegistry final {
public:
    [[nodiscard]] PhysicsObjectID Create(const PhysicsObjectDesc& desc);
    bool Destroy(PhysicsObjectID id);
    [[nodiscard]] bool IsAlive(PhysicsObjectID id) const noexcept;
    [[nodiscard]] const PhysicsObjectDesc* GetDesc(PhysicsObjectID id) const noexcept;
    [[nodiscard]] PhysicsObjectState* GetState(PhysicsObjectID id) noexcept;
    [[nodiscard]] const PhysicsObjectState* GetState(PhysicsObjectID id) const noexcept;
    [[nodiscard]] std::uint32_t ActiveCount() const noexcept;
    [[nodiscard]] std::vector<PhysicsObjectID> ActiveIDs() const;
    [[nodiscard]] std::vector<PhysicsGpuBody> BuildGpuBodySnapshot() const;
    void ApplyGpuBodySnapshot(const PhysicsGpuBody* bodies, std::uint32_t count) noexcept;

private:
    struct Slot final {
        std::uint32_t generation = 1;
        bool alive = false;
        PhysicsObjectDesc desc{};
        PhysicsObjectState state{};
    };

    [[nodiscard]] Slot* Find(PhysicsObjectID id) noexcept;
    [[nodiscard]] const Slot* Find(PhysicsObjectID id) const noexcept;

    std::vector<Slot> slots_;
    std::vector<std::uint32_t> free_indices_;
    std::uint32_t active_count_ = 0;
};

} // namespace XWe::Physics

#pragma once

#include "XWe/Gameplay/Transform.hpp"

#include <cstdint>

namespace XWe::Physics {

// Backend-independent contract for a simulated or query-only physics body.
// Concrete implementations may wrap Bullet, DX12 compute, or another backend.
class IPhysicsObject {
public:
    virtual ~IPhysicsObject() = default;

    [[nodiscard]] virtual std::uint64_t GetObjectId() const noexcept = 0;
    [[nodiscard]] virtual const Gameplay::Transform& GetTransform() const noexcept = 0;
    virtual void SetTransform(const Gameplay::Transform& transform) = 0;

    [[nodiscard]] virtual Gameplay::Vec3 GetLinearVelocity() const noexcept = 0;
    virtual void SetLinearVelocity(const Gameplay::Vec3& velocity) = 0;

    [[nodiscard]] virtual float GetMass() const noexcept = 0;
    [[nodiscard]] virtual bool IsStatic() const noexcept = 0;
    [[nodiscard]] virtual bool IsTrigger() const noexcept = 0;

    virtual void ApplyForce(const Gameplay::Vec3& force) = 0;
    virtual void ApplyImpulse(const Gameplay::Vec3& impulse) = 0;
    virtual void SetEnabled(bool enabled) = 0;
    [[nodiscard]] virtual bool IsEnabled() const noexcept = 0;
};

} // namespace XWe::Physics

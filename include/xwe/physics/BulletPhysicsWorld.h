#pragma once
#include <cstdint>
#include <memory>

namespace xwe::physics
{
    struct Vec3 { float x{}, y{}, z{}; };
    struct Quaternion { float x{}, y{}, z{}, w{1.0f}; };
    enum class Shape : std::uint8_t { Box, Sphere };

    struct BodyDesc
    {
        Shape shape{Shape::Box};
        Vec3 halfExtents{0.5f, 0.5f, 0.5f};
        float radius{0.5f};
        float mass{1.0f};
        Vec3 position{};
        float friction{0.8f};
        float restitution{0.05f};
        bool kinematic{false};
    };

    using BodyId = std::uint64_t;

    class BulletPhysicsWorld
    {
    public:
        explicit BulletPhysicsWorld(Vec3 gravity = {0.0f, -9.81f, 0.0f});
        ~BulletPhysicsWorld();
        BulletPhysicsWorld(BulletPhysicsWorld&&) noexcept;
        BulletPhysicsWorld& operator=(BulletPhysicsWorld&&) noexcept;
        BulletPhysicsWorld(const BulletPhysicsWorld&) = delete;
        BulletPhysicsWorld& operator=(const BulletPhysicsWorld&) = delete;

        BodyId createBody(const BodyDesc& desc);
        bool destroyBody(BodyId id);
        void setGravity(Vec3 gravity);
        void stepSimulation(float deltaSeconds, int maxSubsteps = 8, float fixedStep = 1.0f / 60.0f);
        bool getTransform(BodyId id, Vec3& position, Quaternion& rotation) const;
        bool applyImpulse(BodyId id, Vec3 impulse);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}

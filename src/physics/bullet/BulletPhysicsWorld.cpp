#include "xwe/physics/BulletPhysicsWorld.h"
#include <btBulletDynamicsCommon.h>
#include <unordered_map>
#include <utility>

namespace xwe::physics
{
namespace
{
    btVector3 ToBt(Vec3 v) { return {v.x, v.y, v.z}; }
    Vec3 FromBt(const btVector3& v) { return {v.x(), v.y(), v.z()}; }
}
struct BulletPhysicsWorld::Impl
{
    struct Body
    {
        std::unique_ptr<btCollisionShape> shape;
        std::unique_ptr<btDefaultMotionState> motion;
        std::unique_ptr<btRigidBody> rigid;
    };
    btDefaultCollisionConfiguration configuration;
    btCollisionDispatcher dispatcher{&configuration};
    btDbvtBroadphase broadphase;
    btSequentialImpulseConstraintSolver solver;
    btDiscreteDynamicsWorld world{&dispatcher, &broadphase, &solver, &configuration};
    std::unordered_map<BodyId, Body> bodies;
    BodyId nextId{1};

    explicit Impl(Vec3 gravity) { world.setGravity(ToBt(gravity)); }
    ~Impl()
    {
        for (auto& [id, body] : bodies) { (void)id; world.removeRigidBody(body.rigid.get()); }
        bodies.clear();
    }
};

BulletPhysicsWorld::BulletPhysicsWorld(Vec3 gravity) : m_impl(std::make_unique<Impl>(gravity)) {}
BulletPhysicsWorld::~BulletPhysicsWorld() = default;
BulletPhysicsWorld::BulletPhysicsWorld(BulletPhysicsWorld&&) noexcept = default;
BulletPhysicsWorld& BulletPhysicsWorld::operator=(BulletPhysicsWorld&&) noexcept = default;

BodyId BulletPhysicsWorld::createBody(const BodyDesc& desc)
{
    if (!m_impl || desc.mass < 0.0f) return 0;
    Impl::Body body;
    if (desc.shape == Shape::Sphere)
        body.shape = std::make_unique<btSphereShape>(btScalar(desc.radius > 0.0f ? desc.radius : 0.5f));
    else
        body.shape = std::make_unique<btBoxShape>(ToBt(desc.halfExtents));

    btTransform transform;
    transform.setIdentity();
    transform.setOrigin(ToBt(desc.position));
    const btScalar effectiveMass = desc.kinematic ? btScalar(0) : btScalar(desc.mass);
    btVector3 inertia(0, 0, 0);
    if (effectiveMass > 0) body.shape->calculateLocalInertia(effectiveMass, inertia);
    body.motion = std::make_unique<btDefaultMotionState>(transform);
    btRigidBody::btRigidBodyConstructionInfo info(effectiveMass, body.motion.get(), body.shape.get(), inertia);
    info.m_friction = desc.friction;
    info.m_restitution = desc.restitution;
    body.rigid = std::make_unique<btRigidBody>(info);
    if (desc.kinematic)
    {
        body.rigid->setCollisionFlags(body.rigid->getCollisionFlags() | btCollisionObject::CF_KINEMATIC_OBJECT);
        body.rigid->setActivationState(DISABLE_DEACTIVATION);
    }
    const BodyId id = m_impl->nextId++;
    m_impl->world.addRigidBody(body.rigid.get());
    m_impl->bodies.emplace(id, std::move(body));
    return id;
}
bool BulletPhysicsWorld::destroyBody(BodyId id)
{
    if (!m_impl) return false;
    auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return false;
    m_impl->world.removeRigidBody(it->second.rigid.get());
    m_impl->bodies.erase(it);
    return true;
}
void BulletPhysicsWorld::setGravity(Vec3 gravity) { if (m_impl) m_impl->world.setGravity(ToBt(gravity)); }
void BulletPhysicsWorld::stepSimulation(float dt, int maxSubsteps, float fixedStep)
{
    if (m_impl && dt > 0.0f) m_impl->world.stepSimulation(btScalar(dt), maxSubsteps, btScalar(fixedStep));
}
bool BulletPhysicsWorld::getTransform(BodyId id, Vec3& position, Quaternion& rotation) const
{
    if (!m_impl) return false;
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return false;
    btTransform t; it->second.rigid->getMotionState()->getWorldTransform(t);
    position = FromBt(t.getOrigin());
    const auto q = t.getRotation(); rotation = {q.x(), q.y(), q.z(), q.w()};
    return true;
}
bool BulletPhysicsWorld::applyImpulse(BodyId id, Vec3 impulse)
{
    if (!m_impl) return false;
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end() || it->second.rigid->isStaticOrKinematicObject()) return false;
    it->second.rigid->applyCentralImpulse(ToBt(impulse));
    it->second.rigid->activate(true);
    return true;
}
}

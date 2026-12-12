#pragma once
#include <array>
#include <cstdint>
#include "XWe/World/WorldExport.hpp"
#include "XWe/Animation/XWeEuphoriaController.hpp"

namespace XWe::Animation {
enum class BodyId : std::uint8_t { Pelvis, Torso, Head, UpperArmL, ForearmL, UpperArmR, ForearmR, ThighL, ShinL, FootL, ThighR, ShinR, FootR, Count };
struct RagdollBody final { Vec3 position{},velocity{},rotation{},angularVelocity{}; Vec3 halfExtents{0.12f,0.18f,0.12f}; float mass=5.0f; bool enabled=true,grounded=false; };
struct RagdollJoint final { BodyId parent=BodyId::Pelvis,child=BodyId::Torso; Vec3 parentAnchor{},childAnchor{},restOffset{}; float stiffness=850.0f,damping=48.0f,maxForce=2200.0f; };
struct ActiveRagdollConfig final { Vec3 gravity{0,-9.81f,0}; float groundHeight=0.0f,restitution=0.08f,friction=0.72f; float maxLinearSpeed=45.0f,maxAngularSpeed=30.0f; bool groundCollision=true; };
class XWE_WORLD_API XWeActiveRagdoll final {
public:
 XWeActiveRagdoll();
 void Configure(const ActiveRagdollConfig&);
 void Reset();
 RagdollBody& Body(BodyId); const RagdollBody& Body(BodyId)const;
 bool Connect(const RagdollJoint&);
 void SetJointTarget(BodyId,Vec3 eulerRadians,float stiffness=90.0f,float damping=14.0f,float torqueLimit=180.0f);
 void ApplyImpulse(BodyId,Vec3 impulse,Vec3 worldPoint={});
 void ApplyTorque(BodyId,Vec3 torque);
 void SetMode(EuphoriaMode);
 void Step(float fixedDt);
 [[nodiscard]] EuphoriaMode Mode()const noexcept;
 [[nodiscard]] Vec3 CenterOfMass()const noexcept;
 [[nodiscard]] float TotalKineticEnergy()const noexcept;
 [[nodiscard]] const XWeEuphoriaController& ReflexController()const noexcept;
private:
 struct Drive {Vec3 target{};float stiffness=90,damping=14,limit=180;};
 ActiveRagdollConfig config_{};std::array<RagdollBody,static_cast<std::size_t>(BodyId::Count)> bodies_{};
 std::array<Drive,static_cast<std::size_t>(BodyId::Count)> drives_{};std::array<RagdollJoint,32> joints_{};std::uint32_t jointCount_=0;
 std::array<Vec3,static_cast<std::size_t>(BodyId::Count)> force_{},torque_{};
 XWeEuphoriaController reflex_{};
};
}

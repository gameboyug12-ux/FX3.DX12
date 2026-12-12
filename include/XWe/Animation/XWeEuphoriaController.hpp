#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "XWe/World/WorldExport.hpp"

namespace XWe::Animation {
struct Vec3 final { float x=0,y=0,z=0; };
enum class EuphoriaMode : std::uint8_t { Active, Stagger, Falling, Recovering, Limp };
enum class JointId : std::uint8_t { Root, Pelvis, Spine, Chest, Neck, Head, LeftShoulder, RightShoulder, LeftElbow, RightElbow, LeftWrist, RightWrist, LeftHip, RightHip, LeftKnee, RightKnee, LeftAnkle, RightAnkle, Count };
struct JointDrive final { float stiffness=90.0f, damping=14.0f, maxTorque=180.0f, poseWeight=1.0f; };
struct JointState final { Vec3 targetEuler{}, angularVelocity{}, appliedTorque{}; float damage=0.0f, driveScale=1.0f; };
struct CharacterState final {
 Vec3 position{}, velocity{}, centerOfMass{}, groundNormal{0,1,0};
 float mass=78.0f, height=1.78f, balance=1.0f, health=1.0f;
 bool grounded=true, moving=false;
};
struct Impact final { Vec3 point{}, impulse{}; float severity=1.0f; JointId affected=JointId::Chest; };
struct EuphoriaConfig final {
 float gravity=9.81f, balanceGain=5.5f, reflexGain=3.2f, recoveryThreshold=0.28f;
 float fallThreshold=0.68f, recoveryDelay=0.85f, maxAngularDrive=220.0f;
 bool automaticRecovery=true;
};
struct EuphoriaOutput final { EuphoriaMode mode=EuphoriaMode::Active; Vec3 balanceCorrection{}, rootImpulse{}; float poseBlend=1.0f, ragdollBlend=0.0f; bool requestRecoveryAnimation=false; };
class XWE_WORLD_API XWeEuphoriaController final {
public:
 XWeEuphoriaController();
 void Configure(const EuphoriaConfig&);
 void SetCharacterState(const CharacterState&);
 void SetJointDrive(JointId,const JointDrive&);
 void SetPoseTarget(JointId,Vec3 eulerRadians);
 void ApplyImpact(const Impact&);
 void SetMode(EuphoriaMode);
 EuphoriaOutput Update(float dt);
 const CharacterState& Character() const noexcept;
 const JointState& Joint(JointId) const;
 const EuphoriaOutput& Output() const noexcept;
 void Reset();
private:
 EuphoriaConfig config_{}; CharacterState character_{}; std::array<JointDrive,static_cast<std::size_t>(JointId::Count)> drives_{};
 std::array<JointState,static_cast<std::size_t>(JointId::Count)> joints_{}; EuphoriaOutput output_{};
 float staggerTime_=0.0f, recoveryTime_=0.0f, impactEnergy_=0.0f;
};
}

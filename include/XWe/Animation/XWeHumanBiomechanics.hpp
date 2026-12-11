#pragma once
#include <array>
#include <cstdint>
#include "XWe/Animation/XWeEuphoriaController.hpp"
namespace XWe::Animation {
enum class HumanBone : std::uint8_t { Root,Pelvis,SpineLower,SpineMid,SpineUpper,Neck,Head,ClavicleL,UpperArmL,ForearmL,HandL,FingerL,ClavicleR,UpperArmR,ForearmR,HandR,FingerR,HipL,ThighL,PatellaL,ShinL,AnkleL,FootL,ToeL,HipR,ThighR,PatellaR,ShinR,AnkleR,FootR,ToeR,Count };
enum class HumanJoint : std::uint8_t { RootPelvis,Lumbar,Thoracic,Cervical,Neck,ShoulderL,ElbowL,WristL,ShoulderR,ElbowR,WristR,HipL,KneeL,AnkleL,HipR,KneeR,AnkleR,Count };
enum class MuscleGroup : std::uint8_t { Core,NeckFlexors,NeckExtensors,Pectorals,Latissimus,DeltoidL,BicepsL,TricepsL,ForearmL,DeltoidR,BicepsR,TricepsR,ForearmR,GlutealsL,QuadricepsL,HamstringsL,CalfL,GlutealsR,QuadricepsR,HamstringsR,CalfR,Count };
enum class TissueKind : std::uint8_t { Skin,Muscle,Tendon,Ligament,Bone,Organ,Nerve,Count };
struct BoneNode final { HumanBone parent=HumanBone::Root; Vec3 localPosition{},worldPosition{},localEuler{},angularVelocity{}; float length=0.1f,mass=1.0f; bool present=true; };
struct JointBiomechanics final { HumanBone parent=HumanBone::Root,child=HumanBone::Pelvis; Vec3 minEuler{-1,-1,-1},maxEuler{1,1,1}; float stiffness=1000,damping=55,breakThreshold=12000,integrity=1.0f; bool enabled=true; };
struct MuscleUnit final { float strength=1,activation=0,fatigue=0,tear=0; Vec3 forceDirection{}; };
struct TissueStatus final { float integrity=1,vascularity=1,healingRate=0.001f; bool critical=false; };
struct HumanSkeletonConfig final { float gravity=9.81f,simulationScale=1,healingMultiplier=1; bool passiveHealing=false; };
struct TraumaResult final { float absorbed=0,remaining=0; bool fracture=false,criticalInjury=false,nerveDamage=false; };\nstruct BonePhysicsBinding final { std::uint16_t bodyIndex=0xffff; float massScale=1.0f; bool bound=false; };\nstruct MuscleMotorOutput final { HumanJoint joint=HumanJoint::RootPelvis; Vec3 torque{}; float activation=0; bool enabled=false; };\nstruct NeuralStatus final { float signal=1.0f,conduction=1.0f; bool severed=false,blocked=false; };\nstruct NervePath final { HumanBone origin=HumanBone::SpineUpper,target=HumanBone::HandL; float conductionVelocity=55.0f,integrity=1.0f; bool motor=true,sensory=true; };
class XWE_WORLD_API XWeHumanBiomechanics final {
public:
 XWeHumanBiomechanics(); void Reset(); void Configure(const HumanSkeletonConfig&);
 BoneNode& Bone(HumanBone); const BoneNode& Bone(HumanBone)const;
 JointBiomechanics& Joint(HumanJoint); const JointBiomechanics& Joint(HumanJoint)const;
 MuscleUnit& Muscle(MuscleGroup); const MuscleUnit& Muscle(MuscleGroup)const;
 TissueStatus& Tissue(HumanBone,TissueKind); const TissueStatus& Tissue(HumanBone,TissueKind)const;
 TraumaResult ApplyTrauma(HumanBone,TissueKind,float joules,float penetration=0);
 void SetMuscleActivation(MuscleGroup,float); void SetPoseTarget(HumanBone,Vec3); void Step(float dt);\n bool BindBoneToBody(HumanBone,std::uint16_t bodyIndex,float massScale=1.0f); void UnbindBone(HumanBone); [[nodiscard]] const BonePhysicsBinding& PhysicsBinding(HumanBone)const;\n [[nodiscard]] MuscleMotorOutput MotorOutput(HumanJoint)const; TraumaResult PropagateFracture(HumanBone,float severity);
 [[nodiscard]] float Vitality()const noexcept; [[nodiscard]] bool IsCritical()const noexcept;
private:
 HumanSkeletonConfig config_{}; std::array<BoneNode,static_cast<std::size_t>(HumanBone::Count)> bones_{};
 std::array<JointBiomechanics,static_cast<std::size_t>(HumanJoint::Count)> joints_{};
 std::array<MuscleUnit,static_cast<std::size_t>(MuscleGroup::Count)> muscles_{};
 std::array<std::array<TissueStatus,static_cast<std::size_t>(TissueKind::Count)>,static_cast<std::size_t>(HumanBone::Count)> tissues_{};
 std::array<Vec3,static_cast<std::size_t>(HumanBone::Count)> targets_{};\n std::array<BonePhysicsBinding,static_cast<std::size_t>(HumanBone::Count)> physicsBindings_{};\n std::array<NeuralStatus,static_cast<std::size_t>(HumanBone::Count)> neural_{}; std::array<NervePath,static_cast<std::size_t>(HumanBone::Count)> nervePaths_{}; float vitality_=1; bool critical_=false;
};
}

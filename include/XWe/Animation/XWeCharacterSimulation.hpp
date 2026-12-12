#pragma once
#include <vector>
#include "XWe/Animation/XWeHumanRagdollAdapter.hpp"
#include "XWe/Animation/XWeNeuralNetwork.hpp"
namespace XWe::Animation {
struct CharacterTransform final { Vec3 position{}; float yawRadians=0; };
struct ProjectileImpact final { Vec3 worldPoint{},worldDirection{},impulse{}; float energyJoules=80.0f,penetration=0.35f; };
struct CharacterHitReport final { HumanBone bone=HumanBone::Root; Vec3 characterPoint{},characterDirection{}; float absorbedEnergy=0,remainingEnergy=0; TraumaResult trauma{}; bool resolved=false; };
class XWE_WORLD_API XWeCharacterSimulation final {
public:
 XWeCharacterSimulation(); void SetTransform(const CharacterTransform&t){transform_=t;} [[nodiscard]] const CharacterTransform& Transform()const noexcept{return transform_;}
 CharacterHitReport QueueProjectileImpact(const ProjectileImpact&); void Tick(float frameDelta); void FixedTick(float dt);
 XWeHumanBiomechanics& Human()noexcept{return human_;} XWeNeuralNetwork& Neural()noexcept{return neural_;} XWeActiveRagdoll& Ragdoll()noexcept{return ragdoll_;}
 [[nodiscard]] float SimulationTime()const noexcept{return simulationTime_;}
private:
 Vec3 ToCharacterPoint(Vec3)const noexcept; Vec3 ToCharacterDirection(Vec3)const noexcept; HumanBone ResolveBone(Vec3 local)const noexcept; void ApplyImpact(const ProjectileImpact&,CharacterHitReport&);
 XWeHumanBiomechanics human_;XWeNeuralNetwork neural_;XWeActiveRagdoll ragdoll_;XWeHumanRagdollAdapter adapter_;CharacterTransform transform_{};std::vector<ProjectileImpact>pending_;float accumulator_=0,simulationTime_=0;static constexpr float FixedStep=1.0f/120.0f;static constexpr int MaxSubsteps=8;
};
}

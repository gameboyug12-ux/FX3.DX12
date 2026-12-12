#pragma once
#include "XWe/Animation/XWeHumanBiomechanics.hpp"
#include <array>
namespace XWe::Animation {
enum class NeuralRegion : std::uint8_t { Brain,Brainstem,CervicalCord,ThoracicCord,LumbarCord,SacralCord,Count };
enum class PeripheralNerve : std::uint8_t { BrachialPlexusL,BrachialPlexusR,RadialL,MedianL,UlnarL,RadialR,MedianR,UlnarR,FemoralL,SciaticL,TibialL,CommonFibularL,FemoralR,SciaticR,TibialR,CommonFibularR,Vagus,Count };
enum class AutonomicFunction : std::uint8_t { HeartRate,Breathing,Digestive,Bladder,Sweating,Count };
struct NeuralRegionState final { float integrity=1.0f,signal=1.0f; bool injured=false,disconnected=false; };
struct PeripheralNerveState final { float integrity=1.0f,conduction=1.0f; bool motor=true,sensory=true,blocked=false; };
struct AutonomicState final { float drive=1.0f; bool impaired=false; };
struct NeuralInjuryReport final { NeuralRegion region=NeuralRegion::Brain; float damage=0; bool motorDeficit=false,sensoryDeficit=false,autonomicDeficit=false; };
class XWE_WORLD_API XWeNeuralNetwork final {
public:
 XWeNeuralNetwork();
 void Reset();
 NeuralInjuryReport DamageRegion(NeuralRegion,float severity);
 NeuralInjuryReport DamagePeripheralNerve(PeripheralNerve,float severity);
 void SetBrainMotorCommand(float signal);
 [[nodiscard]] float BrainMotorCommand()const noexcept;
 [[nodiscard]] float MotorSignal(HumanBone)const noexcept;
 [[nodiscard]] bool MotorControlAvailable(HumanBone)const noexcept;
 [[nodiscard]] bool SensationAvailable(HumanBone)const noexcept;
 [[nodiscard]] const NeuralRegionState& Region(NeuralRegion)const;
 [[nodiscard]] const PeripheralNerveState& Nerve(PeripheralNerve)const;
 [[nodiscard]] const AutonomicState& Autonomic(AutonomicFunction)const;
 void Step(float dt);
 void ApplyTo(XWeHumanBiomechanics&)const;
private:
 float RouteIntegrity(HumanBone)const noexcept;
 std::array<NeuralRegionState,static_cast<std::size_t>(NeuralRegion::Count)> regions_{};
 std::array<PeripheralNerveState,static_cast<std::size_t>(PeripheralNerve::Count)> nerves_{};
 std::array<AutonomicState,static_cast<std::size_t>(AutonomicFunction::Count)> autonomic_{};
 float brainCommand_=1.0f;
};
}

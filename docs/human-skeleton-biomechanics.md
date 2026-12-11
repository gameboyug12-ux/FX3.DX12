# XWe Full Human Skeleton & Biomechanics

`XWeHumanBiomechanics` is a renderer/physics-independent anatomical character data model, not a medical simulator.

## Rig inventory

- 31 hierarchical bone nodes: root/pelvis, 5 spinal/neck/head segments, bilateral clavicle–upper arm–forearm–hand–finger chains, and bilateral hip–thigh–patella–shin–ankle–foot–toe chains.
- 17 named biomechanical joints with local Euler limit envelopes, stiffness, damping, integrity and break threshold: root/pelvis, lumbar/thoracic/cervical/neck, shoulders/elbows/wrists, hips/knees/ankles.
- Muscle groups: core, neck flexor/extensor, chest/back, paired deltoid/biceps/triceps/forearm, gluteals/quadriceps/hamstrings/calves.
- Tissue channels per bone segment: skin, muscle, tendon, ligament, bone, organ, nerve. Each has integrity, vascularity, healing-rate and critical-region flag.
- Trauma entry point returns absorbed/remaining energy, fracture/critical/nerve flags; muscle activation/fatigue/tear and optional passive healing are represented.

## C++ example

```cpp
#include <XWe/Animation/XWeHumanBiomechanics.hpp>
using namespace XWe::Animation;

XWeHumanBiomechanics human;
human.SetMuscleActivation(MuscleGroup::QuadricepsL, 0.75f);
human.SetPoseTarget(HumanBone::SpineUpper, {0.0f, 0.08f, 0.0f});
const auto injury = human.ApplyTrauma(HumanBone::ThighL, TissueKind::Bone, 95.0f, 0.2f);
human.Step(1.0f / 60.0f);
```

## Limits / integration

This is a gameplay-oriented stylized abstraction: Euler joint limits, tissue integrity heuristics and skeletal hierarchy are not anatomical fidelity, deformable FEM, bleeding/organ physiology, or a validated injury model. It currently does not solve full collision contacts or automatically bind this hierarchy to the active-ragdoll rigid bodies. The next integration layer should map bone nodes to physics bodies, drive muscle groups into joint motors, apply impulses from contact manifolds, and use the renderer's skinning skeleton for visible pose.

## Physics / motor bridge APIs

- `BindBoneToBody(HumanBone, bodyIndex, massScale)` and `PhysicsBinding()` store the stable mapping to a physics backend body slot.
- `MotorOutput(HumanJoint)` computes a muscle-activation-scaled PD torque suggestion, gated by joint enable/integrity. The physics adapter should apply it as a motor torque with the joint's angular limits.
- `PropagateFracture(HumanBone, severity)` reduces bone integrity and cascades partial integrity loss into attached joint, ligament and tendon records; critical-bone damage can reduce vitality.

The binding is currently an index contract (no direct dependency on the ragdoll backend), intentionally allowing Bullet/custom physics/DX12 adapters to own body handles. The motor output is a torque command proposal, not yet auto-applied by `XWeActiveRagdoll::Step`; adapter wiring must convert bone indices to `BodyId`/engine handles and submit the output each physics tick.

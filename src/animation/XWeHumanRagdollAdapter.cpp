#include "XWe/Animation/XWeHumanRagdollAdapter.hpp"
namespace XWe::Animation {
void XWeHumanRagdollAdapter::Step(XWeHumanBiomechanics& human,XWeActiveRagdoll& ragdoll,float dt)const{
 human.Step(dt);
 auto drive=[&](HumanJoint joint,BodyId body){const auto m=human.MotorOutput(joint);if(m.enabled&&m.activation>0.001f)ragdoll.ApplyTorque(body,m.torque);};
 drive(HumanJoint::RootPelvis,BodyId::Pelvis);
 drive(HumanJoint::Lumbar,BodyId::Torso);drive(HumanJoint::Thoracic,BodyId::Torso);
 drive(HumanJoint::Cervical,BodyId::Head);drive(HumanJoint::Neck,BodyId::Head);
 drive(HumanJoint::ShoulderL,BodyId::UpperArmL);drive(HumanJoint::ElbowL,BodyId::ForearmL);
 drive(HumanJoint::ShoulderR,BodyId::UpperArmR);drive(HumanJoint::ElbowR,BodyId::ForearmR);
 drive(HumanJoint::HipL,BodyId::ThighL);drive(HumanJoint::KneeL,BodyId::ShinL);drive(HumanJoint::AnkleL,BodyId::FootL);
 drive(HumanJoint::HipR,BodyId::ThighR);drive(HumanJoint::KneeR,BodyId::ShinR);drive(HumanJoint::AnkleR,BodyId::FootR);
 ragdoll.Step(dt);
}
}

#include "XWe/Animation/XWeActiveRagdoll.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
using namespace XWe::Animation;
void check(bool ok,const char* message) { if (!ok) { std::cerr << message << '\n'; std::exit(1); } }
int main() {
  constexpr float dt=1.0f/120.0f;
  XWeActiveRagdoll r;
  r.ApplyTorque(BodyId::Torso,{0,0,4}); r.Step(dt);
  check(r.Body(BodyId::Torso).angularVelocity.z > 0.001f,"queued torque was lost");
  r.Reset(); auto& torso=r.Body(BodyId::Torso); auto point=torso.position; point.x+=0.2f;
  r.ApplyImpulse(BodyId::Torso,{0,0,2},point);
  check(std::abs(torso.angularVelocity.y)>0.01f,"off-center impulse did not change angular velocity");
  r.Reset(); auto kneePoint=r.Body(BodyId::ShinL).position;
  r.ApplyImpulse(BodyId::ShinL,{0,0,2},kneePoint);
  check(r.ReflexController().Joint(JointId::LeftKnee).damage > 0.0f,"impact was routed to the wrong joint");
  r.Reset(); r.SetMode(EuphoriaMode::Limp); r.SetJointTarget(BodyId::Torso,{0,0,0.5f}); r.Step(dt);
  check(std::abs(r.Body(BodyId::Torso).angularVelocity.z)<0.0001f,"limp mode applied pose drive");
  r.Reset(); for(int i=0;i<240;i++)r.Step(dt);
  check(r.ReflexController().Character().grounded,"ground contacts not reported");
  check(std::isfinite(r.CenterOfMass().y),"non-finite center of mass");
}

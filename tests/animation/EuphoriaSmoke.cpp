#include "XWe/Animation/XWeEuphoriaController.hpp"
#include "XWe/Animation/XWeActiveRagdoll.hpp"
#include <cassert>
using namespace XWe::Animation;
int main(){XWeEuphoriaController c;CharacterState s;s.mass=80;s.grounded=true;c.SetCharacterState(s);Impact h;h.impulse={0,0,95};h.severity=1.4f;h.affected=JointId::Chest;c.ApplyImpact(h);auto o=c.Update(1.0f/60.0f);assert(o.mode==EuphoriaMode::Stagger||o.mode==EuphoriaMode::Falling);for(int i=0;i<120;++i)c.Update(1.0f/60.0f);XWeActiveRagdoll rag;auto before=rag.CenterOfMass();rag.ApplyImpulse(BodyId::Torso,{0,0,35},before);for(int i=0;i<180;++i)rag.Step(1.0f/60.0f);assert(rag.TotalKineticEnergy()>=0.0f);assert(rag.CenterOfMass().y>-10.0f);return 0;}

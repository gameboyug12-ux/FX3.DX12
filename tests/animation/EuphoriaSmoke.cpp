#include "XWe/Animation/XWeEuphoriaController.hpp"
#include <cassert>
using namespace XWe::Animation;
int main(){XWeEuphoriaController c;CharacterState s;s.mass=80;s.grounded=true;c.SetCharacterState(s);Impact h;h.impulse={0,0,95};h.severity=1.4f;h.affected=JointId::Chest;c.ApplyImpact(h);auto o=c.Update(1.0f/60.0f);assert(o.mode==EuphoriaMode::Stagger||o.mode==EuphoriaMode::Falling);for(int i=0;i<120;++i)c.Update(1.0f/60.0f);return 0;}

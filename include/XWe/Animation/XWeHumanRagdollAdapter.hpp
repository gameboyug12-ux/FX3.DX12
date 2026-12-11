#pragma once
#include "XWe/Animation/XWeHumanBiomechanics.hpp"
#include "XWe/Animation/XWeActiveRagdoll.hpp"
namespace XWe::Animation {
// Bridges the detailed semantic skeleton/muscle controller to the current
// 13-body coarse rigid-body ragdoll. This is intentionally an explicit mapping.
class XWE_WORLD_API XWeHumanRagdollAdapter final {
public:
 void Step(XWeHumanBiomechanics& human, XWeActiveRagdoll& ragdoll, float fixedDt) const;
};
}

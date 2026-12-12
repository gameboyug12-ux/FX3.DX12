#include "xwe/gameplay/WeaponSystem.h"
#include <cassert>

int main() {
    using namespace xwe::gameplay;
    WeaponSystem weapon({"test_rifle", 3, 6, 0.1f, 0.5f, 3});
    assert(weapon.snapshot().magazine == 3);
    assert(weapon.setFireMode(FireMode::Automatic));
    assert(weapon.setAttachment("optic", "reflex"));
    assert(weapon.tryFire() == WeaponResult::Fired);
    assert(weapon.tryFire() == WeaponResult::Cooldown);
    weapon.tick(0.1f);
    assert(weapon.tryFire() == WeaponResult::Fired);
    weapon.tick(0.1f);
    assert(weapon.tryFire() == WeaponResult::Fired);
    assert(weapon.beginReload());
    weapon.tick(0.5f);
    const auto state = weapon.snapshot();
    assert(state.magazine == 3 && state.reserve == 3 && !state.reloading);
    return 0;
}

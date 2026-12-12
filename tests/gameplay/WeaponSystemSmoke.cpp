#include "xwe/gameplay/WeaponSystem.h"
#include "xwe/gameplay/AmmoSystem.h"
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
    AmmoFactory ammoFactory;
    auto q3 = ammoFactory.Create("556", AmmoQuality::Q3_Improved);
    assert(q3 && q3->definition().damageMultiplier > 1.0f);
    AmmoDefinition custom{"meta_custom", AmmoQuality::Q4_Premium, 1.7f, 1.4f, 1.2f, 2.0f};
    XWesAmmo preserved(custom);
    assert(preserved.definition().damageMultiplier == 1.7f);
    AmmoInventory inventory;
    assert(inventory.Add("556", AmmoQuality::Q2_Standard, 4));
    assert(inventory.Count("556", AmmoQuality::Q2_Standard) == 4);
    return 0;
}

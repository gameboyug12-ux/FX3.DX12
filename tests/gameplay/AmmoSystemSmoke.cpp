#include "xwe/gameplay/AmmoSystem.h"
#include <cassert>
#include <cmath>
#include <stdexcept>
#include <utility>

class CustomAmmo final : public xwe::gameplay::XWesAmmo {
public:
    explicit CustomAmmo(xwe::gameplay::AmmoDefinition d) : XWesAmmo(std::move(d)) {}
    std::string_view className() const noexcept override { return "CustomAmmo"; }
};

int main() {
    using namespace xwe::gameplay;
    AmmoDefinition custom{"custom_556", AmmoQuality::Q4_Premium, 1.7f, 2.2f, 0.8f, 3.5f};
    CustomAmmo ammo(custom);
    assert(ammo.definition().typeId == custom.typeId);
    assert(ammo.quality() == AmmoQuality::Q4_Premium);
    assert(std::abs(ammo.definition().damageMultiplier - 1.7f) < 1e-6f);
    assert(std::abs(ammo.definition().penetrationMultiplier - 2.2f) < 1e-6f);
    assert(std::abs(ammo.definition().velocityMultiplier - 0.8f) < 1e-6f);
    assert(std::abs(ammo.definition().priceMultiplier - 3.5f) < 1e-6f);
    AmmoFactory factory;
    auto tier = factory.Create("factory_556", AmmoQuality::Q4_Premium);
    assert(tier && tier->className() == "XWesAmmoQ4");
    assert(std::abs(tier->definition().damageMultiplier - 1.22f) < 1e-6f);
    assert(std::abs(tier->definition().priceMultiplier - 1.80f) < 1e-6f);
    AmmoInventory inventory;
    assert(inventory.Add("custom_556", AmmoQuality::Q4_Premium, 30));
    assert(inventory.Count("custom_556", AmmoQuality::Q4_Premium) == 30);
    assert(inventory.Consume("custom_556", AmmoQuality::Q4_Premium, 5));
    assert(inventory.Count("custom_556", AmmoQuality::Q4_Premium) == 25);
    return 0;
}

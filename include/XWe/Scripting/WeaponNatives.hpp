#pragma once

#include "XWe/Scripting/NativeRegistry.hpp"
#include "xwe/gameplay/XWesWeapon.h"
#include "xwe/gameplay/AmmoSystem.h"
#include "xwe/gameplay/BodyArmor.h"

#include <map>
#include <memory>
#include <string>
#include <utility>

namespace XWe::Scripting {

// Keep this object alive for as long as scripts may invoke its registered closures.
class WeaponNativeBindings final {
public:
    WeaponNativeBindings();
    bool RegisterAll(NativeRegistry& registry);
    xwe::gameplay::XWesWeapon* Find(std::string_view id) noexcept;
    xwe::gameplay::WeaponFactory& Factory() noexcept { return factory; }
    xwe::gameplay::AmmoInventory& Ammunition() noexcept { return ammoInventory; }

private:
    xwe::gameplay::WeaponFactory factory;
    xwe::gameplay::AmmoInventory ammoInventory;
    std::map<std::string, std::unique_ptr<xwe::gameplay::XWesBodyArmor>> armorItems;
    xwe::gameplay::ArmorInventory armorInventory;
    std::map<std::string, std::unique_ptr<xwe::gameplay::XWesWeapon>> weapons;
    std::map<std::string, std::string> activePresets;
    std::map<std::string, std::map<std::string, std::string>> inputBindings;
};

} // namespace XWe::Scripting

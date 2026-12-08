#pragma once

#include "XWe/Scripting/NativeRegistry.hpp"
#include "xwe/gameplay/XWesWeapon.h"

#include <map>
#include <memory>
#include <string>
#include <utility>

namespace XWe::Scripting {

// Keep this object alive for as long as scripts may invoke its registered closures.
class WeaponNativeBindings final {
public:
    WeaponNativeBindings();\n    bool RegisterAll(NativeRegistry& registry);
    xwe::gameplay::XWesWeapon* Find(std::string_view id) noexcept;\n    xwe::gameplay::WeaponFactory& Factory() noexcept { return factory; }

private:
    xwe::gameplay::WeaponFactory factory;\n    std::map<std::string, std::unique_ptr<xwe::gameplay::XWesWeapon>> weapons;
    std::map<std::string, std::string> activePresets;
    std::map<std::string, std::map<std::string, std::string>> inputBindings;
};

} // namespace XWe::Scripting

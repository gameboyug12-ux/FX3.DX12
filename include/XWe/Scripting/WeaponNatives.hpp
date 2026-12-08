#pragma once

#include "XWe/Scripting/NativeRegistry.hpp"
#include "xwe/gameplay/WeaponSystem.h"

#include <map>
#include <memory>
#include <string>
#include <utility>

namespace XWe::Scripting {

// Keep this object alive for as long as scripts may invoke its registered closures.
class WeaponNativeBindings final {
public:
    bool RegisterAll(NativeRegistry& registry);
    xwe::gameplay::WeaponSystem* Find(std::string_view id) noexcept;

private:
    std::map<std::string, std::unique_ptr<xwe::gameplay::WeaponSystem>> weapons;
    std::map<std::string, std::string> activePresets;
    std::map<std::string, std::map<std::string, std::string>> inputBindings;
};

} // namespace XWe::Scripting

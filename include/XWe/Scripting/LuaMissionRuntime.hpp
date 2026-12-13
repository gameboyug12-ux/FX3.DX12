#pragma once
#include "XWe/Scripting/NativeRegistry.hpp"
#include <string_view>
namespace XWe::Scripting {
class XWE_SCRIPT_API LuaMissionRuntime {
public:
 explicit LuaMissionRuntime(NativeRegistry& registry);
 ScriptResult Execute(std::string_view source) const;
private: NativeRegistry& registry;
};
}
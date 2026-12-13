#pragma once
#include "XWe/Scripting/NativeRegistry.hpp"
#include <map>
#include <string>
#include <unordered_map>

namespace XWe::Scripting {
// Stateful, engine-neutral mission primitives. Keep this binding object alive
// while its registry is used; callbacks capture this instance.
class XWE_SCRIPT_API MissionNativeBindings final {
public:
    bool RegisterAll(NativeRegistry& registry);
    void Reset();
private:
    std::unordered_map<std::string, ScriptValue> values;
    std::unordered_map<std::string, bool> flags;
    std::unordered_map<std::string, bool> objectives;
    std::unordered_map<std::string, std::int64_t> counters;
    std::unordered_map<std::string, std::string> labels;
};
}

#pragma once
#include "XWe/Scripting/LuaMissionRuntime.hpp"
#include <cstddef>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

namespace XWe::Scripting {
struct MissionDispatchResult final {
    std::string event;
    std::string function;
    ScriptResult result;
};

// Game-thread event bridge. Callbacks may enqueue more events; they are drained
// after the current callback and never recursively dispatched.
class XWE_SCRIPT_API MissionScriptDispatcher final {
public:
    explicit MissionScriptDispatcher(LuaMissionRuntime& runtime,
                                     std::size_t queueLimit = 256);
    bool Bind(std::string eventName, std::string functionName);
    bool Enqueue(std::string eventName,
                 std::vector<ScriptValue> arguments = {});
    std::vector<MissionDispatchResult> Drain(std::size_t maxEvents = 64);
    void Clear();
    [[nodiscard]] std::size_t Pending() const noexcept;
private:
    struct Binding { std::string eventName; std::string functionName; };
    struct Event { std::string eventName; std::vector<ScriptValue> arguments; };
    LuaMissionRuntime& runtime_;
    std::size_t queueLimit_;
    bool draining_ = false;
    std::vector<Binding> bindings_;
    std::deque<Event> queue_;
};
}

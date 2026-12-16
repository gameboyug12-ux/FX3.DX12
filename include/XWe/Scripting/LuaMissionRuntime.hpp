#pragma once
#include "XWe/Scripting/NativeRegistry.hpp"
#include <memory>
#include <span>
#include <string_view>

namespace XWe::Scripting {
class XWE_SCRIPT_API LuaMissionRuntime final {
public:
    explicit LuaMissionRuntime(NativeRegistry& registry,
        std::span<const std::string_view> allowedNatives = {});
    ~LuaMissionRuntime();
    LuaMissionRuntime(const LuaMissionRuntime&) = delete;
    LuaMissionRuntime& operator=(const LuaMissionRuntime&) = delete;
    LuaMissionRuntime(LuaMissionRuntime&&) noexcept;
    LuaMissionRuntime& operator=(LuaMissionRuntime&&) noexcept;

    // Executes a Lua 5.4 chunk in the persistent, restricted mission state.
    ScriptResult Execute(std::string_view source) const;
    // Invokes a previously defined callback such as OnMissionStart.
    ScriptResult Call(std::string_view function,
                      std::span<const ScriptValue> arguments = {}) const;
    void SetMissionId(std::string_view missionId) const;
    [[nodiscard]] bool IsReady() const noexcept;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}

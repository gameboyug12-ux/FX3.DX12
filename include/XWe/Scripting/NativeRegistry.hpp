#pragma once

#include <cstdint>
#include <functional>
#include <shared_mutex>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

#if defined(XWE_SCRIPT_STATIC)
#define XWE_SCRIPT_API
#elif defined(XWE_SCRIPT_BUILD)
#define XWE_SCRIPT_API __declspec(dllexport)
#else
#define XWE_SCRIPT_API __declspec(dllimport)
#endif

namespace XWe::Scripting
{
    using ScriptValue = std::variant<std::monostate, bool, std::int64_t, double, std::string>;
    using NativeFunction = std::function<ScriptValue(std::span<const ScriptValue>)>;

    class XWE_SCRIPT_API NativeRegistry
    {
    public:
        bool Register(std::string name, NativeFunction function);
        bool Unregister(std::string_view name);
        bool Contains(std::string_view name) const;
        std::vector<std::string> Names() const;
        ScriptValue Invoke(std::string_view name, std::span<const ScriptValue> arguments) const;

    private:
        mutable std::shared_mutex mutex;
        std::unordered_map<std::string, NativeFunction> natives;
    };

    struct ScriptResult
    {
        bool success = false;
        std::size_t line = 0;
        std::string message;
        ScriptValue returnValue;
    };

    class XWE_SCRIPT_API ScriptRuntime
    {
    public:
        explicit ScriptRuntime(NativeRegistry& registry);
        ScriptResult Execute(std::string_view source) const;

    private:
        NativeRegistry& registry;
    };
}

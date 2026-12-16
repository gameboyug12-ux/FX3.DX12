#include "XWe/Scripting/NativeRegistry.hpp"
#include "XWe/Scripting/Compiler.hpp"
#include "XWe/Scripting/VirtualMachine.hpp"

#include <algorithm>
#include <mutex>
#include <stdexcept>

namespace XWe::Scripting
{
    bool NativeRegistry::Register(std::string name, NativeFunction function)
    {
        if (name.empty() || !function) return false;
        std::unique_lock lock(mutex);
        return natives.emplace(std::move(name), std::move(function)).second;
    }

    bool NativeRegistry::Unregister(std::string_view name)
    {
        std::unique_lock lock(mutex);
        return natives.erase(std::string(name)) != 0;
    }

    bool NativeRegistry::Contains(std::string_view name) const
    {
        std::shared_lock lock(mutex);
        return natives.contains(std::string(name));
    }

    std::vector<std::string> NativeRegistry::Names() const
    {
        std::shared_lock lock(mutex);
        std::vector<std::string> names;
        names.reserve(natives.size());
        for (const auto& entry : natives) names.push_back(entry.first);
        std::sort(names.begin(), names.end());
        return names;
    }

    ScriptValue NativeRegistry::Invoke(std::string_view name, std::span<const ScriptValue> arguments) const
    {
        NativeFunction function;
        {
            std::shared_lock lock(mutex);
            const auto iterator = natives.find(std::string(name));
            if (iterator == natives.end())
            {
                throw std::runtime_error("Native not registered: " + std::string(name));
            }
            function = iterator->second;
        }
        return function(arguments);
    }

    ScriptRuntime::ScriptRuntime(NativeRegistry& nativeRegistry) : registry(nativeRegistry) {}

    ScriptResult ScriptRuntime::Execute(std::string_view source) const
    {
        const CompileResult compiled = XwsCompiler{}.Compile(source);
        if (!compiled.success)
        {
            ScriptResult result;
            result.line = compiled.line;
            result.message = compiled.message;
            return result;
        }
        return XwsVirtualMachine(registry).Execute(compiled.module);
    }
}

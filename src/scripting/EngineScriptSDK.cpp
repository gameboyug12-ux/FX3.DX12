#include "XWe/Scripting/EngineScriptSDK.hpp"
#include <stdexcept>
#include <string>

namespace XWe::Scripting
{
EngineScriptSDK::EngineScriptSDK(NativeRegistry& nativeRegistry, VmOptions vmOptions)
    : registry(nativeRegistry), options(vmOptions)
{
}

CompileResult EngineScriptSDK::Compile(std::string_view source) const
{
    return XwsCompiler{}.Compile(source);
}

std::vector<std::uint8_t> EngineScriptSDK::CompileToXwb(std::string_view source,
                                                        std::string& error) const
{
    const auto compiled = Compile(source);
    if (!compiled.success)
    {
        error = "XWS line " + std::to_string(compiled.line) + ": " + compiled.message;
        return {};
    }
    try
    {
        error.clear();
        return XwbModule::Serialize(compiled.module);
    }
    catch (const std::exception& e)
    {
        error = e.what();
        return {};
    }
}

ScriptResult EngineScriptSDK::Execute(const BytecodeModule& module) const
{
    return XwsVirtualMachine(registry, options).Execute(module);
}

ScriptResult EngineScriptSDK::ExecuteXwb(std::span<const std::uint8_t> bytes) const
{
    const auto loaded = XwbModule::Deserialize(bytes);
    if (!loaded.success)
    {
        ScriptResult result;
        result.message = "XWB load failed: " + loaded.message;
        return result;
    }
    return Execute(loaded.module);
}
}

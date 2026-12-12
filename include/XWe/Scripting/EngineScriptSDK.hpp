#pragma once
#include "XWe/Scripting/BinaryModule.hpp"
#include "XWe/Scripting/Compiler.hpp"
#include "XWe/Scripting/VirtualMachine.hpp"

namespace XWe::Scripting
{
    // Engine-facing facade: compile source to XWB, load validated XWB, execute in VM.
    class XWE_SCRIPT_API EngineScriptSDK
    {
    public:
        explicit EngineScriptSDK(NativeRegistry& registry, VmOptions options = {});
        CompileResult Compile(std::string_view source) const;
        std::vector<std::uint8_t> CompileToXwb(std::string_view source,
                                               std::string& error) const;
        ScriptResult Execute(const BytecodeModule& module) const;
        ScriptResult ExecuteXwb(std::span<const std::uint8_t> bytes) const;

    private:
        NativeRegistry& registry;
        VmOptions options;
    };
}

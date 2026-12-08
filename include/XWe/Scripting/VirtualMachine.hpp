#pragma once
#include "XWe/Scripting/Bytecode.hpp"
#include <cstdint>

namespace XWe::Scripting
{
    struct VmOptions
    {
        std::uint64_t instructionBudget = 1'000'000;
        std::uint32_t maxLocals = 65'536;
        std::uint32_t maxArguments = 4'096;
        std::uint32_t maxStackEntries = 1'000'000;
    };

    class XWE_SCRIPT_API XwsVirtualMachine
    {
    public:
        explicit XwsVirtualMachine(NativeRegistry& registry, VmOptions options = {});
        ScriptResult Execute(const BytecodeModule& module) const;

    private:
        NativeRegistry& registry;
        VmOptions options;
    };
}

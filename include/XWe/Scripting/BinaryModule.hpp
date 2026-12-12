#pragma once
#include "XWe/Scripting/Bytecode.hpp"
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace XWe::Scripting
{
    struct ModuleResult
    {
        bool success = false;
        std::string message;
        BytecodeModule module;
    };

    class XWE_SCRIPT_API XwbModule
    {
    public:
        static std::vector<std::uint8_t> Serialize(const BytecodeModule& module);
        static ModuleResult Deserialize(std::span<const std::uint8_t> bytes,
                                       std::size_t maxBytes = 16 * 1024 * 1024);
    };
}

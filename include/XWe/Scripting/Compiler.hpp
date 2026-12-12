#pragma once
#include "XWe/Scripting/Bytecode.hpp"
#include <string>
#include <string_view>

namespace XWe::Scripting
{
    struct CompileResult
    {
        bool success = false;
        std::size_t line = 0;
        std::string message;
        BytecodeModule module;
    };

    class XWE_SCRIPT_API XwsCompiler
    {
    public:
        CompileResult Compile(std::string_view source) const;
    };
}

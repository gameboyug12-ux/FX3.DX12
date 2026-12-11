#pragma once
#include "XWe/Scripting/NativeRegistry.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace XWe::Scripting
{
    enum class OpCode : std::uint8_t
    {
        LoadConstant = 1,
        LoadLocal = 2,
        StoreLocal = 3,
        CallNative = 4,
        Pop = 5,
        Halt = 6
    };

    struct Instruction
    {
        OpCode opcode = OpCode::Halt;
        std::uint32_t operand = 0;
        std::uint32_t argumentCount = 0;
        std::uint32_t sourceLine = 0;
    };

    struct BytecodeModule
    {
        std::uint16_t formatVersion = 1;
        std::uint32_t localCount = 0;
        std::vector<ScriptValue> constants;
        std::vector<Instruction> instructions;
    };
}

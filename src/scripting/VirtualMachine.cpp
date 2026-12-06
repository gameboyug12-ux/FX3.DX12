#include "XWe/Scripting/VirtualMachine.hpp"
#include <stdexcept>
#include <string>
#include <vector>

namespace XWe::Scripting
{
XwsVirtualMachine::XwsVirtualMachine(NativeRegistry& nativeRegistry, VmOptions vmOptions)
    : registry(nativeRegistry), options(vmOptions)
{
}

ScriptResult XwsVirtualMachine::Execute(const BytecodeModule& module) const
{
    ScriptResult result;
    std::vector<ScriptValue> locals;
    std::vector<ScriptValue> stack;
    std::uint64_t executed = 0;

    if (module.formatVersion != 1)
    {
        result.message = "Unsupported bytecode module version.";
        return result;
    }
    if (module.localCount > options.maxLocals)
    {
        result.message = "Module local count exceeds VM limit.";
        return result;
    }
    if (module.constants.size() > 1'000'000 || module.instructions.size() > 4'000'000)
    {
        result.message = "Module table size exceeds VM safety limits.";
        return result;
    }
    locals.resize(module.localCount);

    auto fail = [&](std::uint32_t line, const std::string& message)
    {
        result.success = false;
        result.line = line;
        result.message = message;
    };

    for (const auto& instruction : module.instructions)
    {
        if (++executed > options.instructionBudget)
        {
            fail(instruction.sourceLine, "VM instruction budget exceeded.");
            return result;
        }

        try
        {
            switch (instruction.opcode)
            {
            case OpCode::LoadConstant:
                if (instruction.operand >= module.constants.size())
                    throw std::runtime_error("Constant index out of range.");
                if (stack.size() >= options.maxStackEntries)
                    throw std::runtime_error("VM operand stack limit exceeded.");
                stack.push_back(module.constants[instruction.operand]);
                break;
            case OpCode::LoadLocal:
                if (instruction.operand >= locals.size())
                    throw std::runtime_error("Local index out of range.");
                if (stack.size() >= options.maxStackEntries)
                    throw std::runtime_error("VM operand stack limit exceeded.");
                stack.push_back(locals[instruction.operand]);
                break;
            case OpCode::StoreLocal:
                if (instruction.operand >= locals.size())
                    throw std::runtime_error("Local index out of range.");
                if (stack.empty()) throw std::runtime_error("Operand stack underflow on StoreLocal.");
                locals[instruction.operand] = std::move(stack.back());
                stack.pop_back();
                break;
            case OpCode::CallNative:
            {
                if (instruction.operand >= module.constants.size())
                    throw std::runtime_error("Native-name constant index out of range.");
                const auto* name = std::get_if<std::string>(&module.constants[instruction.operand]);
                if (!name) throw std::runtime_error("CallNative operand is not a string constant.");
                if (instruction.argumentCount > options.maxArguments)
                    throw std::runtime_error("Native argument count exceeds VM limit.");
                if (stack.size() < instruction.argumentCount)
                    throw std::runtime_error("Operand stack underflow on CallNative.");
                std::vector<ScriptValue> args(instruction.argumentCount);
                for (std::size_t i = instruction.argumentCount; i > 0; --i)
                {
                    args[i - 1] = std::move(stack.back());
                    stack.pop_back();
                }
                result.returnValue = registry.Invoke(*name, args);
                if (stack.size() >= options.maxStackEntries)
                    throw std::runtime_error("VM operand stack limit exceeded.");
                stack.push_back(result.returnValue);
                break;
            }
            case OpCode::Pop:
                if (stack.empty()) throw std::runtime_error("Operand stack underflow on Pop.");
                stack.pop_back();
                break;
            case OpCode::Halt:
                result.success = true;
                result.line = instruction.sourceLine;
                result.message.clear();
                return result;
            default:
                throw std::runtime_error("Invalid opcode in bytecode.");
            }
        }
        catch (const std::exception& e)
        {
            fail(instruction.sourceLine, e.what());
            return result;
        }
    }

    result.success = false;
    result.message = "Bytecode reached end without Halt.";
    return result;
}
}

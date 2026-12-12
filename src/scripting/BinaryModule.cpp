#include "XWe/Scripting/BinaryModule.hpp"
#include <bit>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace XWe::Scripting
{
namespace
{
    class Writer
    {
    public:
        std::vector<std::uint8_t> data;
        template<class T> void Number(T value)
        {
            static_assert(std::is_integral_v<T>);
            using U = std::make_unsigned_t<T>;
            U bits = static_cast<U>(value);
            for (std::size_t i = 0; i < sizeof(T); ++i)
                data.push_back(static_cast<std::uint8_t>((bits >> (i * 8)) & 0xff));
        }
        void Bytes(const void* p, std::size_t size)
        {
            const auto* bytes = static_cast<const std::uint8_t*>(p);
            data.insert(data.end(), bytes, bytes + size);
        }
        void String(const std::string& value)
        {
            if (value.size() > std::numeric_limits<std::uint32_t>::max())
                throw std::runtime_error("String exceeds XWB format limit.");
            Number<std::uint32_t>(static_cast<std::uint32_t>(value.size()));
            Bytes(value.data(), value.size());
        }
    };

    class Reader
    {
    public:
        explicit Reader(std::span<const std::uint8_t> input) : bytes(input) {}
        template<class T> T Number()
        {
            static_assert(std::is_integral_v<T>);
            if (Remaining() < sizeof(T)) throw std::runtime_error("Truncated XWB integer.");
            using U = std::make_unsigned_t<T>;
            U value = 0;
            for (std::size_t i = 0; i < sizeof(T); ++i)
                value |= static_cast<U>(bytes[position++]) << (i * 8);
            return static_cast<T>(value);
        }
        std::string String()
        {
            const auto length = Number<std::uint32_t>();
            if (length > Remaining()) throw std::runtime_error("Truncated XWB string.");
            std::string value(reinterpret_cast<const char*>(bytes.data() + position), length);
            position += length;
            return value;
        }
        void Read(void* destination, std::size_t count)
        {
            if (count > Remaining()) throw std::runtime_error("Truncated XWB payload.");
            std::memcpy(destination, bytes.data() + position, count);
            position += count;
        }
        std::size_t Remaining() const { return bytes.size() - position; }
    private:
        std::span<const std::uint8_t> bytes;
        std::size_t position = 0;
    };
}

std::vector<std::uint8_t> XwbModule::Serialize(const BytecodeModule& module)
{
    if (module.formatVersion != 1) throw std::runtime_error("Unsupported XWB version for serialization.");
    if (module.localCount > 65'536 || module.constants.size() > 1'000'000 || module.instructions.size() > 4'000'000)
        throw std::runtime_error("Module exceeds XWB serialization limits.");

    Writer writer;
    const char magic[4] = {'X','W','B','\0'};
    writer.Bytes(magic, sizeof(magic));
    writer.Number<std::uint16_t>(module.formatVersion);
    writer.Number<std::uint16_t>(0);
    writer.Number<std::uint32_t>(module.localCount);
    writer.Number<std::uint32_t>(static_cast<std::uint32_t>(module.constants.size()));
    writer.Number<std::uint32_t>(static_cast<std::uint32_t>(module.instructions.size()));

    for (const auto& value : module.constants)
    {
        writer.Number<std::uint8_t>(static_cast<std::uint8_t>(value.index()));
        switch (value.index())
        {
        case 0: break;
        case 1: writer.Number<std::uint8_t>(std::get<bool>(value) ? 1 : 0); break;
        case 2: writer.Number<std::int64_t>(std::get<std::int64_t>(value)); break;
        case 3:
        {
            const auto bits = std::bit_cast<std::uint64_t>(std::get<double>(value));
            writer.Number<std::uint64_t>(bits);
            break;
        }
        case 4: writer.String(std::get<std::string>(value)); break;
        default: throw std::runtime_error("Invalid ScriptValue type.");
        }
    }

    for (const auto& instruction : module.instructions)
    {
        writer.Number<std::uint8_t>(static_cast<std::uint8_t>(instruction.opcode));
        writer.Number<std::uint32_t>(instruction.operand);
        writer.Number<std::uint32_t>(instruction.argumentCount);
        writer.Number<std::uint32_t>(instruction.sourceLine);
    }
    return std::move(writer.data);
}

ModuleResult XwbModule::Deserialize(std::span<const std::uint8_t> bytes, std::size_t maxBytes)
{
    ModuleResult result;
    try
    {
        if (bytes.size() > maxBytes) throw std::runtime_error("XWB exceeds configured maximum size.");
        if (bytes.size() < 20) throw std::runtime_error("XWB header is incomplete.");
        Reader reader(bytes);
        char magic[4]{};
        reader.Read(magic, sizeof(magic));
        if (std::memcmp(magic, "XWB\0", 4) != 0) throw std::runtime_error("Invalid XWB magic.");
        const auto version = reader.Number<std::uint16_t>();
        (void)reader.Number<std::uint16_t>();
        if (version != 1) throw std::runtime_error("Unsupported XWB bytecode version.");
        auto& module = result.module;
        module.formatVersion = version;
        module.localCount = reader.Number<std::uint32_t>();
        const auto constantCount = reader.Number<std::uint32_t>();
        const auto instructionCount = reader.Number<std::uint32_t>();
        if (module.localCount > 65'536 || constantCount > 1'000'000 || instructionCount > 4'000'000)
            throw std::runtime_error("XWB declares unreasonable table sizes.");

        module.constants.reserve(constantCount);
        for (std::uint32_t i = 0; i < constantCount; ++i)
        {
            const auto type = reader.Number<std::uint8_t>();
            switch (type)
            {
            case 0: module.constants.emplace_back(std::monostate{}); break;
            case 1:
            {
                const auto b = reader.Number<std::uint8_t>();
                if (b > 1) throw std::runtime_error("Invalid XWB boolean value.");
                module.constants.emplace_back(b != 0);
                break;
            }
            case 2: module.constants.emplace_back(reader.Number<std::int64_t>()); break;
            case 3:
            {
                const auto bits = reader.Number<std::uint64_t>();
                module.constants.emplace_back(std::bit_cast<double>(bits));
                break;
            }
            case 4: module.constants.emplace_back(reader.String()); break;
            default: throw std::runtime_error("Unknown XWB constant type.");
            }
        }

        module.instructions.reserve(instructionCount);
        for (std::uint32_t i = 0; i < instructionCount; ++i)
        {
            const auto raw = reader.Number<std::uint8_t>();
            if (raw < static_cast<std::uint8_t>(OpCode::LoadConstant)
                || raw > static_cast<std::uint8_t>(OpCode::Halt))
                throw std::runtime_error("Unknown XWB opcode.");
            Instruction instruction;
            instruction.opcode = static_cast<OpCode>(raw);
            instruction.operand = reader.Number<std::uint32_t>();
            instruction.argumentCount = reader.Number<std::uint32_t>();
            instruction.sourceLine = reader.Number<std::uint32_t>();
            module.instructions.push_back(instruction);
        }
        if (reader.Remaining() != 0) throw std::runtime_error("Unexpected trailing bytes after XWB module.");
        result.success = true;
    }
    catch (const std::exception& e)
    {
        result.message = e.what();
    }
    return result;
}
}

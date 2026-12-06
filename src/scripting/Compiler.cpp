#include "XWe/Scripting/Compiler.hpp"
#include <charconv>
#include <cctype>
#include <stdexcept>
#include <utility>
#include <unordered_map>

namespace XWe::Scripting
{
namespace
{
    std::string Trim(std::string value)
    {
        const auto first = value.find_first_not_of(" \t\r");
        if (first == std::string::npos) return {};
        const auto last = value.find_last_not_of(" \t\r");
        return value.substr(first, last - first + 1);
    }

    ScriptValue ParseLiteral(const std::string& token)
    {
        if (token == "true") return true;
        if (token == "false") return false;
        if (token == "null") return std::monostate{};
        if (token.size() >= 2 && token.front() == '"' && token.back() == '"')
        {
            std::string value;
            for (std::size_t i = 1; i + 1 < token.size(); ++i)
            {
                char c = token[i];
                if (c == '\\' && i + 2 < token.size())
                {
                    const char escaped = token[++i];
                    if (escaped == 'n') value.push_back('\n');
                    else if (escaped == 't') value.push_back('\t');
                    else value.push_back(escaped);
                }
                else value.push_back(c);
            }
            return value;
        }
        std::int64_t integer = 0;
        auto ir = std::from_chars(token.data(), token.data() + token.size(), integer);
        if (ir.ec == std::errc{} && ir.ptr == token.data() + token.size()) return integer;
        double real = 0.0;
        auto fr = std::from_chars(token.data(), token.data() + token.size(), real);
        if (fr.ec == std::errc{} && fr.ptr == token.data() + token.size()) return real;
        throw std::runtime_error("Expected literal or previously declared local: " + token);
    }

    std::vector<std::string> SplitArguments(std::string_view text)
    {
        std::vector<std::string> result;
        std::size_t start = 0;
        bool quoted = false;
        bool escaped = false;
        for (std::size_t i = 0; i < text.size(); ++i)
        {
            const char c = text[i];
            if (escaped) { escaped = false; continue; }
            if (quoted && c == '\\') { escaped = true; continue; }
            if (c == '"') { quoted = !quoted; continue; }
            if (c == ',' && !quoted)
            {
                result.push_back(Trim(std::string(text.substr(start, i - start))));
                start = i + 1;
            }
        }
        if (quoted) throw std::runtime_error("Unterminated string in argument list.");
        const auto tail = Trim(std::string(text.substr(start)));
        if (!tail.empty()) result.push_back(tail);
        else if (!result.empty()) throw std::runtime_error("Empty argument.");
        return result;
    }
}

CompileResult XwsCompiler::Compile(std::string_view source) const
{
    CompileResult result;
    if (source.size() > 16 * 1024 * 1024)
    {
        result.message = "XWS source exceeds the 16 MiB compiler limit.";
        return result;
    }
    std::unordered_map<std::string, std::uint32_t> locals;
    auto addConstant = [&](ScriptValue value) -> std::uint32_t
    {
        result.module.constants.push_back(std::move(value));
        return static_cast<std::uint32_t>(result.module.constants.size() - 1);
    };
    auto emit = [&](OpCode op, std::uint32_t operand, std::uint32_t count, std::uint32_t line)
    {
        result.module.instructions.push_back({op, operand, count, line});
    };

    std::size_t lineNo = 0;
    std::size_t offset = 0;
    while (offset <= source.size())
    {
        ++lineNo;
        const auto end = source.find('\n', offset);
        const auto length = end == std::string_view::npos ? source.size() - offset : end - offset;
        std::string line = Trim(std::string(source.substr(offset, length)));
        try
        {
            if (!line.empty() && !line.starts_with("//"))
            {
                if (line.starts_with("let "))
                {
                    const auto eq = line.find('=');
                    if (eq == std::string::npos) throw std::runtime_error("Expected '=' in local declaration.");
                    const std::string name = Trim(line.substr(4, eq - 4));
                    if (name.empty() || (!std::isalpha(static_cast<unsigned char>(name[0])) && name[0] != '_'))
                        throw std::runtime_error("Invalid local identifier.");
                    for (char c : name)
                        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_')
                            throw std::runtime_error("Invalid local identifier.");
                    std::string rhs = Trim(line.substr(eq + 1));
                    if (!rhs.empty() && rhs.back() == ';') rhs.pop_back();
                    rhs = Trim(rhs);
                    std::uint32_t localIndex;
                    const auto existing = locals.find(name);
                    if (existing == locals.end())
                    {
                        localIndex = static_cast<std::uint32_t>(locals.size());
                        locals.emplace(name, localIndex);
                    }
                    else localIndex = existing->second;
                    if (locals.size() > 65'536)
                        throw std::runtime_error("XWS local variable count exceeds VM limit.");

                    const auto variable = locals.find(rhs);
                    if (variable != locals.end())
                        emit(OpCode::LoadLocal, variable->second, 0, static_cast<std::uint32_t>(lineNo));
                    else
                        emit(OpCode::LoadConstant, addConstant(ParseLiteral(rhs)), 0, static_cast<std::uint32_t>(lineNo));
                    emit(OpCode::StoreLocal, localIndex, 0, static_cast<std::uint32_t>(lineNo));
                }
                else if (line.starts_with("native "))
                {
                    std::string call = Trim(line.substr(7));
                    if (!call.empty() && call.back() == ';') call.pop_back();
                    const auto open = call.find('(');
                    const auto close = call.rfind(')');
                    if (open == std::string::npos || close == std::string::npos || close < open)
                        throw std::runtime_error("Expected native function call with parentheses.");
                    const std::string nativeName = Trim(call.substr(0, open));
                    if (nativeName.empty()) throw std::runtime_error("Native function name is empty.");
                    if (!Trim(call.substr(close + 1)).empty())
                        throw std::runtime_error("Unexpected tokens after native call.");
                    bool previousDot = true;
                    for (char c : nativeName)
                    {
                        if (c == '.')
                        {
                            if (previousDot) throw std::runtime_error("Malformed native function name.");
                            previousDot = true;
                        }
                        else
                        {
                            if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_')
                                throw std::runtime_error("Malformed native function name.");
                            previousDot = false;
                        }
                    }
                    if (previousDot) throw std::runtime_error("Native function name cannot end with a dot.");
                    const auto args = SplitArguments(std::string_view(call).substr(open + 1, close - open - 1));
                    for (const auto& arg : args)
                    {
                        const auto local = locals.find(arg);
                        if (local != locals.end())
                            emit(OpCode::LoadLocal, local->second, 0, static_cast<std::uint32_t>(lineNo));
                        else
                            emit(OpCode::LoadConstant, addConstant(ParseLiteral(arg)), 0, static_cast<std::uint32_t>(lineNo));
                    }
                    emit(OpCode::CallNative, addConstant(nativeName), static_cast<std::uint32_t>(args.size()), static_cast<std::uint32_t>(lineNo));
                    emit(OpCode::Pop, 0, 0, static_cast<std::uint32_t>(lineNo));
                }
                else throw std::runtime_error("Expected 'let' declaration or 'native' call.");
            }
        }
        catch (const std::exception& e)
        {
            result.line = lineNo;
            result.message = e.what();
            return result;
        }
        if (end == std::string_view::npos) break;
        offset = end + 1;
    }

    if (result.module.constants.size() > 1'000'000 || result.module.instructions.size() > 4'000'000)
    {
        result.message = "Compiled XWS exceeds bytecode table limits.";
        return result;
    }
    result.module.localCount = static_cast<std::uint32_t>(locals.size());
    emit(OpCode::Halt, 0, 0, static_cast<std::uint32_t>(lineNo));
    result.success = true;
    return result;
}
}

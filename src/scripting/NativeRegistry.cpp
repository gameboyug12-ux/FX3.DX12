#include "XWe/Scripting/NativeRegistry.hpp"

#include <cctype>
#include <charconv>
#include <mutex>
#include <stdexcept>

namespace XWe::Scripting
{
    namespace
    {
        using Variables = std::unordered_map<std::string, ScriptValue>;

        class Parser
        {
        public:
            Parser(std::string_view text, const Variables& scope) : source(text), variables(scope) {}

            std::string Identifier()
            {
                Skip();
                const std::size_t start = position;
                while (position < source.size())
                {
                    const char c = source[position];
                    if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '.')
                    {
                        break;
                    }
                    ++position;
                }

                if (start == position)
                {
                    throw std::runtime_error("Expected identifier.");
                }

                return std::string(source.substr(start, position - start));
            }

            ScriptValue Value()
            {
                Skip();
                if (position >= source.size())
                {
                    throw std::runtime_error("Expected value.");
                }

                if (source[position] == '"')
                {
                    return String();
                }

                const std::size_t start = position;
                while (position < source.size() && source[position] != ',' && source[position] != ')'
                    && source[position] != ';' && source[position] != '=')
                {
                    ++position;
                }

                std::string token(source.substr(start, position - start));
                Trim(token);

                if (token == "true") return true;
                if (token == "false") return false;
                if (token == "null") return std::monostate{};

                std::int64_t integer = 0;
                auto integerResult = std::from_chars(token.data(), token.data() + token.size(), integer);
                if (integerResult.ec == std::errc{} && integerResult.ptr == token.data() + token.size())
                {
                    return integer;
                }

                double real = 0.0;
                auto realResult = std::from_chars(token.data(), token.data() + token.size(), real);
                if (realResult.ec == std::errc{} && realResult.ptr == token.data() + token.size())
                {
                    return real;
                }

                const auto variable = variables.find(token);
                if (variable != variables.end())
                {
                    return variable->second;
                }

                throw std::runtime_error("Unknown variable or unsupported literal: " + token);
            }

            std::vector<ScriptValue> Arguments()
            {
                std::vector<ScriptValue> values;
                Skip();
                Expect('(');
                Skip();

                if (Consume(')'))
                {
                    Finish();
                    return values;
                }

                while (true)
                {
                    values.push_back(Value());
                    Skip();
                    if (Consume(')')) break;
                    Expect(',');
                }

                Finish();
                return values;
            }

            void AssignmentSeparator()
            {
                Skip();
                Expect('=');
            }

            void Finish()
            {
                Skip();
                Consume(';');
                Skip();
                if (position != source.size())
                {
                    throw std::runtime_error("Unexpected trailing tokens.");
                }
            }

        private:
            std::string String()
            {
                Expect('"');
                std::string result;
                while (position < source.size())
                {
                    const char c = source[position++];
                    if (c == '"') return result;
                    if (c == '\\' && position < source.size())
                    {
                        const char escaped = source[position++];
                        if (escaped == 'n') result.push_back('\n');
                        else if (escaped == 't') result.push_back('\t');
                        else result.push_back(escaped);
                    }
                    else
                    {
                        result.push_back(c);
                    }
                }
                throw std::runtime_error("Unterminated string.");
            }

            void Skip()
            {
                while (position < source.size() && std::isspace(static_cast<unsigned char>(source[position])))
                {
                    ++position;
                }
            }

            bool Consume(char c)
            {
                if (position < source.size() && source[position] == c)
                {
                    ++position;
                    return true;
                }
                return false;
            }

            void Expect(char c)
            {
                if (!Consume(c))
                {
                    throw std::runtime_error(std::string("Expected '") + c + "'.");
                }
            }

            static void Trim(std::string& value)
            {
                const auto first = value.find_first_not_of(" \t\r\n");
                if (first == std::string::npos)
                {
                    value.clear();
                    return;
                }
                const auto last = value.find_last_not_of(" \t\r\n");
                value = value.substr(first, last - first + 1);
            }

            std::string_view source;
            const Variables& variables;
            std::size_t position = 0;
        };
    }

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
        ScriptResult result;
        Variables variables;
        std::size_t lineNumber = 0;
        std::size_t lineStart = 0;

        while (lineStart <= source.size())
        {
            ++lineNumber;
            const std::size_t lineEnd = source.find('\n', lineStart);
            const std::size_t length = lineEnd == std::string_view::npos ? source.size() - lineStart : lineEnd - lineStart;
            std::string_view line = source.substr(lineStart, length);
            const std::size_t first = line.find_first_not_of(" \t\r");

            if (first != std::string_view::npos && !line.substr(first).starts_with("//"))
            {
                try
                {
                    line = line.substr(first);
                    if (line.starts_with("let "))
                    {
                        Parser parser(line.substr(4), variables);
                        const std::string variableName = parser.Identifier();
                        parser.AssignmentSeparator();
                        const ScriptValue value = parser.Value();
                        parser.Finish();
                        variables[variableName] = value;
                    }
                    else if (line.starts_with("native "))
                    {
                        Parser parser(line.substr(7), variables);
                        const std::string nativeName = parser.Identifier();
                        const std::vector<ScriptValue> arguments = parser.Arguments();
                        result.returnValue = registry.Invoke(nativeName, arguments);
                    }
                    else
                    {
                        throw std::runtime_error("Expected 'let' declaration or 'native' call.");
                    }
                }
                catch (const std::exception& exception)
                {
                    result.success = false;
                    result.line = lineNumber;
                    result.message = exception.what();
                    return result;
                }
            }

            if (lineEnd == std::string_view::npos) break;
            lineStart = lineEnd + 1;
        }

        result.success = true;
        result.line = lineNumber;
        return result;
    }
}

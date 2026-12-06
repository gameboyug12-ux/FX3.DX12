#include "XWe/Scripting/NativeRegistry.hpp"

#include <cctype>
#include <charconv>
#include <mutex>
#include <stdexcept>

namespace XWe::Scripting
{
    namespace
    {
        class LineParser
        {
        public:
            explicit LineParser(std::string_view text) : source(text) {}

            std::string ParseNativeName()
            {
                SkipWhitespace();
                const std::size_t start = position;

                while (position < source.size())
                {
                    const char value = source[position];
                    if (!std::isalnum(static_cast<unsigned char>(value)) && value != '_' && value != '.')
                    {
                        break;
                    }
                    ++position;
                }

                if (start == position)
                {
                    throw std::runtime_error("Expected native identifier.");
                }

                return std::string(source.substr(start, position - start));
            }

            std::vector<ScriptValue> ParseArguments()
            {
                std::vector<ScriptValue> values;
                SkipWhitespace();
                Expect('(');
                SkipWhitespace();

                if (Consume(')'))
                {
                    Finish();
                    return values;
                }

                while (true)
                {
                    values.push_back(ParseValue());
                    SkipWhitespace();

                    if (Consume(')'))
                    {
                        break;
                    }

                    Expect(',');
                }

                Finish();
                return values;
            }

        private:
            ScriptValue ParseValue()
            {
                SkipWhitespace();

                if (position >= source.size())
                {
                    throw std::runtime_error("Expected argument value.");
                }

                if (source[position] == '"')
                {
                    return ParseString();
                }

                const std::size_t start = position;
                while (position < source.size() && source[position] != ',' && source[position] != ')')
                {
                    ++position;
                }

                std::string token(source.substr(start, position - start));
                Trim(token);

                if (token == "true")
                {
                    return true;
                }
                if (token == "false")
                {
                    return false;
                }
                if (token == "null")
                {
                    return std::monostate{};
                }

                std::int64_t integer = 0;
                const auto integerResult = std::from_chars(token.data(), token.data() + token.size(), integer);
                if (integerResult.ec == std::errc{} && integerResult.ptr == token.data() + token.size())
                {
                    return integer;
                }

                double number = 0.0;
                const auto numberResult = std::from_chars(token.data(), token.data() + token.size(), number);
                if (numberResult.ec == std::errc{} && numberResult.ptr == token.data() + token.size())
                {
                    return number;
                }

                throw std::runtime_error("Unsupported literal: " + token);
            }

            std::string ParseString()
            {
                Expect('"');
                std::string value;

                while (position < source.size())
                {
                    const char character = source[position++];
                    if (character == '"')
                    {
                        return value;
                    }

                    if (character == '\\' && position < source.size())
                    {
                        const char escaped = source[position++];
                        if (escaped == 'n')
                        {
                            value.push_back('\n');
                        }
                        else if (escaped == 't')
                        {
                            value.push_back('\t');
                        }
                        else
                        {
                            value.push_back(escaped);
                        }
                        continue;
                    }

                    value.push_back(character);
                }

                throw std::runtime_error("Unterminated string literal.");
            }

            void Finish()
            {
                SkipWhitespace();
                if (Consume(';'))
                {
                    SkipWhitespace();
                }

                if (position != source.size())
                {
                    throw std::runtime_error("Unexpected trailing characters.");
                }
            }

            void SkipWhitespace()
            {
                while (position < source.size() && std::isspace(static_cast<unsigned char>(source[position])))
                {
                    ++position;
                }
            }

            bool Consume(char expected)
            {
                if (position < source.size() && source[position] == expected)
                {
                    ++position;
                    return true;
                }
                return false;
            }

            void Expect(char expected)
            {
                if (!Consume(expected))
                {
                    throw std::runtime_error(std::string("Expected '") + expected + "'.");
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
            std::size_t position = 0;
        };
    }

    bool NativeRegistry::Register(std::string name, NativeFunction function)
    {
        if (name.empty() || !function)
        {
            return false;
        }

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
        std::size_t lineNumber = 0;
        std::size_t lineStart = 0;

        while (lineStart <= source.size())
        {
            ++lineNumber;
            const std::size_t lineEnd = source.find('\n', lineStart);
            const std::size_t length = lineEnd == std::string_view::npos
                ? source.size() - lineStart
                : lineEnd - lineStart;
            const std::string_view line = source.substr(lineStart, length);
            const std::size_t first = line.find_first_not_of(" \t\r");

            if (first != std::string_view::npos && !line.substr(first).starts_with("//"))
            {
                try
                {
                    LineParser parser(line.substr(first));
                    const std::string nativeName = parser.ParseNativeName();
                    const std::vector<ScriptValue> arguments = parser.ParseArguments();
                    result.returnValue = registry.Invoke(nativeName, arguments);
                }
                catch (const std::exception& exception)
                {
                    result.success = false;
                    result.line = lineNumber;
                    result.message = exception.what();
                    return result;
                }
            }

            if (lineEnd == std::string_view::npos)
            {
                break;
            }

            lineStart = lineEnd + 1;
        }

        result.success = true;
        result.line = lineNumber;
        return result;
    }
}

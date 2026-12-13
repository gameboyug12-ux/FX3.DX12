#pragma once
#include "XWe/Scripting/BinaryModule.hpp"
#include <string>
#include <string_view>
#include <vector>
namespace XWe::Scripting {
class XWE_SCRIPT_API LuaMissionCompiler {
public:
 std::vector<std::uint8_t> CompileToXwb(std::string_view source, std::string& error) const;
};
}
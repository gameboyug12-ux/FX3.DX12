#pragma once
#include "XWe/Scripting/BinaryModule.hpp"
#include <string>
#include <string_view>
#include <vector>
namespace XWe::Scripting {
class XWE_SCRIPT_API LuaMissionCompiler {
public:
 // Legacy compatibility path: translates the old Lua-like statement subset into XWS/XWB.
 std::vector<std::uint8_t> CompileToXwb(std::string_view source, std::string& error) const;
 // Compiles real Lua 5.4 source to a target-compatible Lua binary chunk (.luac).
 std::vector<std::uint8_t> CompileToLuaBytecode(std::string_view source, std::string& error) const;
};
}
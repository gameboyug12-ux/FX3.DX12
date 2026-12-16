#pragma once
#include <memory>
#include <string>
#include <string_view>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include "XWe/Scripting/LuaMissionABI.h"

namespace XWe::Scripting {
// Native engine SDK facade over the complete Lua 5.4 C ABI.
class LuaMissionSDK final {
public:
    LuaMissionSDK();
    ~LuaMissionSDK();
    LuaMissionSDK(const LuaMissionSDK&) = delete;
    LuaMissionSDK& operator=(const LuaMissionSDK&) = delete;
    LuaMissionSDK(LuaMissionSDK&&) noexcept;
    LuaMissionSDK& operator=(LuaMissionSDK&&) noexcept;

    lua_State* state() noexcept;
    const lua_State* state() const noexcept;
    bool run(std::string_view source, std::string* error = nullptr);
    bool runFile(const char* path, std::string* error = nullptr);
    bool callGlobal(const char* name, int nargs = 0, int nresults = 0,
                    std::string* error = nullptr);
    void registerFunction(const char* name, lua_CFunction fn);
    void setMissionId(std::string_view id);
private:
    lua_State* L_{};
};
}

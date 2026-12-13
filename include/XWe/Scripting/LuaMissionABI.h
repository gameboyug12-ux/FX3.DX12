#pragma once
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Creates a Lua 5.4 state with base/table/string/math/coroutine/utf8 only.
   IO, OS, package, debug and dynamic source/file loaders are not exposed. */
lua_State* xwe_lua_mission_create(void);
void xwe_lua_mission_destroy(lua_State* state);
#ifdef __cplusplus
}
#endif

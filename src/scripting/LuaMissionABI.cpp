#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

extern "C" lua_State* xwe_lua_mission_create(void) {
    lua_State* L = luaL_newstate();
    if (!L) return nullptr;
    luaL_requiref(L, LUA_GNAME, luaopen_base, 1); lua_pop(L, 1);
    luaL_requiref(L, LUA_TABLIBNAME, luaopen_table, 1); lua_pop(L, 1);
    luaL_requiref(L, LUA_STRLIBNAME, luaopen_string, 1); lua_pop(L, 1);
    luaL_requiref(L, LUA_MATHLIBNAME, luaopen_math, 1); lua_pop(L, 1);
    luaL_requiref(L, LUA_COLIBNAME, luaopen_coroutine, 1); lua_pop(L, 1);
    luaL_requiref(L, LUA_UTF8LIBNAME, luaopen_utf8, 1); lua_pop(L, 1);
    // Remove filesystem/dynamic loading entry points from the mission sandbox.
    lua_pushnil(L); lua_setglobal(L, "dofile");
    lua_pushnil(L); lua_setglobal(L, "loadfile");
    lua_pushnil(L); lua_setglobal(L, "load");
    return L;
}
extern "C" void xwe_lua_mission_destroy(lua_State* L) { if (L) lua_close(L); }

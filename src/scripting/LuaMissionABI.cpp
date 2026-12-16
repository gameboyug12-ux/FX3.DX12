#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <new>

namespace {
constexpr std::size_t kMissionLuaMemoryLimit = 64u * 1024u * 1024u;
struct MissionAllocator { std::size_t used=0; };

void* missionAllocator(void* user,void* ptr,std::size_t oldSize,std::size_t newSize) {
    auto* state=static_cast<MissionAllocator*>(user);
    if(newSize==0) {
        if(ptr) { state->used=oldSize>state->used?0:state->used-oldSize; std::free(ptr); }
        return nullptr;
    }
    const std::size_t effectiveOld=ptr?oldSize:0;
    if(newSize>effectiveOld && newSize-effectiveOld>kMissionLuaMemoryLimit-state->used) return nullptr;
    void* next=std::realloc(ptr,newSize);
    if(!next) return nullptr;
    if(newSize>=effectiveOld) state->used+=newSize-effectiveOld;
    else state->used-=effectiveOld-newSize;
    return next;
}
}

extern "C" lua_State* xwe_lua_mission_create(void) {
    auto* allocator=new(std::nothrow) MissionAllocator{};
    if(!allocator) return nullptr;
    lua_State* L=lua_newstate(&missionAllocator,allocator);
    if(!L) { delete allocator; return nullptr; }
    luaL_requiref(L,LUA_GNAME,luaopen_base,1); lua_pop(L,1);
    luaL_requiref(L,LUA_TABLIBNAME,luaopen_table,1); lua_pop(L,1);
    luaL_requiref(L,LUA_STRLIBNAME,luaopen_string,1); lua_pop(L,1);
    luaL_requiref(L,LUA_MATHLIBNAME,luaopen_math,1); lua_pop(L,1);
    luaL_requiref(L,LUA_COLIBNAME,luaopen_coroutine,1); lua_pop(L,1);
    luaL_requiref(L,LUA_UTF8LIBNAME,luaopen_utf8,1); lua_pop(L,1);
    // Mission scripts have no filesystem, process, dynamic module or debug access.
    for(const char* name:{"dofile","loadfile","load","collectgarbage","require"}) {
        lua_pushnil(L); lua_setglobal(L,name);
    }
    return L;
}
extern "C" void xwe_lua_mission_destroy(lua_State* L) {
    if(!L) return;
    void* user=nullptr;
    lua_getallocf(L,nullptr,&user);
    lua_close(L);
    delete static_cast<MissionAllocator*>(user);
}

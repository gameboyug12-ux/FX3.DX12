#include "XWe/Scripting/LuaMissionSDK.hpp"
#include <string>
#include <utility>
namespace XWe::Scripting {
LuaMissionSDK::LuaMissionSDK() : L_(xwe_lua_mission_create()) {}
LuaMissionSDK::~LuaMissionSDK(){ if(L_) xwe_lua_mission_destroy(L_); }
LuaMissionSDK::LuaMissionSDK(LuaMissionSDK&& o) noexcept : L_(std::exchange(o.L_,nullptr)) {}
LuaMissionSDK& LuaMissionSDK::operator=(LuaMissionSDK&& o) noexcept { if(this!=&o){if(L_)xwe_lua_mission_destroy(L_);L_=std::exchange(o.L_,nullptr);}return *this;}
lua_State* LuaMissionSDK::state() noexcept{return L_;}
const lua_State* LuaMissionSDK::state() const noexcept{return L_;}
bool LuaMissionSDK::run(std::string_view src,std::string* error){if(!L_){if(error)*error="Lua state allocation failed";return false;}int s=luaL_loadbuffer(L_,src.data(),src.size(),"mission")||lua_pcall(L_,0,LUA_MULTRET,0);if(s){if(error)*error=lua_tostring(L_,-1)?lua_tostring(L_,-1):"Lua execution error";lua_pop(L_,1);return false;}return true;}
bool LuaMissionSDK::runFile(const char* path,std::string* error){if(!L_||!path){if(error)*error="Invalid Lua state or path";return false;}int s=luaL_loadfile(L_,path)||lua_pcall(L_,0,LUA_MULTRET,0);if(s){if(error)*error=lua_tostring(L_,-1)?lua_tostring(L_,-1):"Lua file execution error";lua_pop(L_,1);return false;}return true;}
bool LuaMissionSDK::callGlobal(const char* n,int nargs,int nresults,std::string* error){if(!L_||!n){if(error)*error="Invalid state or function name";return false;}lua_getglobal(L_,n);if(!lua_isfunction(L_,-1)){lua_pop(L_,1);if(error)*error="Global is not a function";return false;}if(lua_pcall(L_,nargs,nresults,0)){if(error)*error=lua_tostring(L_,-1)?lua_tostring(L_,-1):"Lua call failed";lua_pop(L_,1);return false;}return true;}
void LuaMissionSDK::registerFunction(const char* n,lua_CFunction f){if(L_&&n&&f){lua_pushcfunction(L_,f);lua_setglobal(L_,n);}}
void LuaMissionSDK::setMissionId(std::string_view id){if(L_){lua_pushlstring(L_,id.data(),id.size());lua_setglobal(L_,"MISSION_ID");}}
}

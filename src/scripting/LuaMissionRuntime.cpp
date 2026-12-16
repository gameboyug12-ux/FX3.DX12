#include "XWe/Scripting/LuaMissionRuntime.hpp"
#include "XWe/Scripting/LuaMissionSDK.hpp"
#include <algorithm>
#include <charconv>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace XWe::Scripting {
namespace {
bool pushValue(lua_State* L, const ScriptValue& value) {
    if (std::holds_alternative<std::monostate>(value)) lua_pushnil(L);
    else if (const auto* v=std::get_if<bool>(&value)) lua_pushboolean(L,*v);
    else if (const auto* v=std::get_if<std::int64_t>(&value)) lua_pushinteger(L,static_cast<lua_Integer>(*v));
    else if (const auto* v=std::get_if<double>(&value)) lua_pushnumber(L,static_cast<lua_Number>(*v));
    else if (const auto* v=std::get_if<std::string>(&value)) {
        if(v->size()>1024u*1024u) return false;
        lua_pushlstring(L,v->data(),v->size());
    } else lua_pushnil(L);
    return true;
}
bool readValue(lua_State* L,int index,ScriptValue& out) {
    switch(lua_type(L,index)) {
        case LUA_TNIL: out=std::monostate{}; return true;
        case LUA_TBOOLEAN: out=lua_toboolean(L,index)!=0; return true;
        case LUA_TNUMBER:
            if(lua_isinteger(L,index)) out=static_cast<std::int64_t>(lua_tointeger(L,index));
            else out=static_cast<double>(lua_tonumber(L,index));
            return true;
        case LUA_TSTRING: {
            std::size_t n=0; const char* s=lua_tolstring(L,index,&n);
            if(n>1024u*1024u) return false;
            out=std::string(s,n); return true;
        }
        default: return false;
    }
}
int nativeDispatch(lua_State* L) {
    auto* registry=static_cast<NativeRegistry*>(lua_touserdata(L,lua_upvalueindex(1)));
    std::size_t nameSize=0;
    const char* name=lua_tolstring(L,lua_upvalueindex(2),&nameSize);
    if(!registry||!name) { lua_pushnil(L); lua_pushliteral(L,"invalid native binding"); return 2; }
    try {
        const int count=lua_gettop(L);
        if(count>64) { lua_pushnil(L); lua_pushliteral(L,"native argument limit exceeded"); return 2; }
        std::vector<ScriptValue> args; args.reserve(static_cast<std::size_t>(count));
        for(int i=1;i<=count;++i) {
            ScriptValue value;
            if(!readValue(L,i,value)) { lua_pushnil(L); lua_pushfstring(L,"unsupported native argument type at index %d",i); return 2; }
            args.push_back(std::move(value));
        }
        const ScriptValue result=registry->Invoke(std::string_view(name,nameSize),args);
        if(!pushValue(L,result)){lua_pushnil(L);lua_pushliteral(L,"native return string exceeds 1 MiB");return 2;}
        return 1;
    } catch(const std::exception& e) {
        lua_pushnil(L); lua_pushstring(L,e.what()); return 2;
    } catch(...) {
        lua_pushnil(L); lua_pushliteral(L,"unknown native exception"); return 2;
    }
}
void installNative(lua_State* L,NativeRegistry& registry,const std::string& name) {
    std::vector<std::string> parts;
    std::size_t begin=0;
    while(begin<=name.size()) {
        const auto dot=name.find('.',begin);
        const auto end=dot==std::string::npos?name.size():dot;
        if(end==begin) return;
        parts.emplace_back(name.substr(begin,end-begin));
        if(dot==std::string::npos) break;
        begin=dot+1;
    }
    if(parts.empty()) return;
    if(parts.size()==1) {
        lua_pushlightuserdata(L,&registry);
        lua_pushlstring(L,name.data(),name.size());
        lua_pushcclosure(L,&nativeDispatch,2);
        lua_setglobal(L,parts[0].c_str());
        return;
    }
    lua_getglobal(L,parts[0].c_str());
    if(!lua_istable(L,-1)) {
        lua_pop(L,1); lua_newtable(L); lua_pushvalue(L,-1); lua_setglobal(L,parts[0].c_str());
    }
    for(std::size_t i=1;i+1<parts.size();++i) {
        lua_getfield(L,-1,parts[i].c_str());
        if(!lua_istable(L,-1)) {
            lua_pop(L,1); lua_newtable(L); lua_pushvalue(L,-1); lua_setfield(L,-3,parts[i].c_str());
        }
        lua_remove(L,-2);
    }
    lua_pushlightuserdata(L,&registry);
    lua_pushlstring(L,name.data(),name.size());
    lua_pushcclosure(L,&nativeDispatch,2);
    lua_setfield(L,-2,parts.back().c_str());
    lua_pop(L,1);
}
void instructionHook(lua_State* L,lua_Debug*) {
    auto** remaining=static_cast<int**>(lua_getextraspace(L));
    if(!remaining||!*remaining) return;
    **remaining-=1000;
    if(**remaining<=0) luaL_error(L,"mission script instruction budget exceeded");
}
std::size_t errorLine(const std::string& message) {
    // Lua errors normally contain source:line: text.
    const auto colon=message.find(':');
    if(colon==std::string::npos) return 0;
    std::size_t value=0; const char* first=message.data()+colon+1;
    const char* last=message.data()+message.size();
    auto parsed=std::from_chars(first,last,value);
    return parsed.ec==std::errc{}?value:0;
}
ScriptResult luaError(lua_State* L) {
    ScriptResult result;
    const char* message=lua_tostring(L,-1);
    result.message=message?message:"Lua mission runtime error";
    result.line=errorLine(result.message);
    lua_pop(L,1);
    return result;
}
}

struct LuaMissionRuntime::Impl {
    explicit Impl(NativeRegistry& r,std::span<const std::string_view> allowed):registry(r) {
        if(!sdk.state()) return;
        for(const auto& name:allowed) {
            if(registry.Contains(name)) installNative(sdk.state(),registry,std::string(name));
        }
    }
    NativeRegistry& registry;
    LuaMissionSDK sdk;
};
LuaMissionRuntime::LuaMissionRuntime(NativeRegistry& registry,std::span<const std::string_view> allowed):impl_(std::make_unique<Impl>(registry,allowed)){}
LuaMissionRuntime::~LuaMissionRuntime()=default;
LuaMissionRuntime::LuaMissionRuntime(LuaMissionRuntime&&) noexcept=default;
LuaMissionRuntime& LuaMissionRuntime::operator=(LuaMissionRuntime&&) noexcept=default;

bool LuaMissionRuntime::IsReady() const noexcept { return impl_&&impl_->sdk.state(); }
void LuaMissionRuntime::SetMissionId(std::string_view id) const {
    if(IsReady()) impl_->sdk.setMissionId(id);
}
ScriptResult LuaMissionRuntime::Execute(std::string_view source) const {
    ScriptResult result;
    if(!IsReady()){result.message="Lua mission state allocation failed";return result;}
    if(source.size()>16u*1024u*1024u){result.message="Mission source exceeds 16 MiB";return result;}
    lua_State* L=impl_->sdk.state();
    int remaining=1000000; *static_cast<int**>(lua_getextraspace(L))=&remaining;
    lua_sethook(L,&instructionHook,LUA_MASKCOUNT,1000);
    const int status=luaL_loadbuffer(L,source.data(),source.size(),"@mission")||lua_pcall(L,0,LUA_MULTRET,0);
    lua_sethook(L,nullptr,0,0); *static_cast<int**>(lua_getextraspace(L))=nullptr;
    if(status!=LUA_OK) return luaError(L);
    if(lua_gettop(L)>0) lua_settop(L,0);
    result.success=true;
    return result;
}
ScriptResult LuaMissionRuntime::Call(std::string_view function,std::span<const ScriptValue> arguments) const {
    ScriptResult result;
    if(!IsReady()){result.message="Lua mission state allocation failed";return result;}
    if(function.empty()||function.size()>256){result.message="Invalid mission callback name";return result;}
    if(arguments.size()>64){result.message="Mission callback argument limit exceeded";return result;}
    lua_State* L=impl_->sdk.state(); lua_settop(L,0);
    std::string name(function); lua_getglobal(L,name.c_str());
    if(!lua_isfunction(L,-1)){lua_settop(L,0);result.message="Mission callback not found: "+name;return result;}
    for(const auto& arg:arguments) {
        if(!pushValue(L,arg)){lua_settop(L,0);result.message="Mission callback string argument exceeds 1 MiB";return result;}
    }
    int remaining=1000000; *static_cast<int**>(lua_getextraspace(L))=&remaining;
    lua_sethook(L,&instructionHook,LUA_MASKCOUNT,1000);
    const int status=lua_pcall(L,static_cast<int>(arguments.size()),1,0);
    lua_sethook(L,nullptr,0,0); *static_cast<int**>(lua_getextraspace(L))=nullptr;
    if(status!=LUA_OK) return luaError(L);
    if(!readValue(L,-1,result.returnValue)){lua_settop(L,0);result.message="Unsupported Lua callback return type";return result;}
    lua_settop(L,0);result.success=true;return result;
}
}

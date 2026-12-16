#include "XWe/Scripting/LuaMissionRuntime.hpp"
namespace XWe::Scripting {
struct LuaMissionRuntime::Impl {};
LuaMissionRuntime::LuaMissionRuntime(NativeRegistry& r,std::span<const std::string_view> allowed):impl_(std::make_unique<Impl>()){(void)r;(void)allowed;}
LuaMissionRuntime::~LuaMissionRuntime()=default;
LuaMissionRuntime::LuaMissionRuntime(LuaMissionRuntime&&) noexcept=default;
LuaMissionRuntime& LuaMissionRuntime::operator=(LuaMissionRuntime&&) noexcept=default;
bool LuaMissionRuntime::IsReady()const noexcept{return false;}
void LuaMissionRuntime::SetMissionId(std::string_view)const{}
ScriptResult LuaMissionRuntime::Execute(std::string_view)const{ScriptResult r;r.message="Lua 5.4 mission runtime is disabled; configure with XWE_ENABLE_LUA54=ON";return r;}
ScriptResult LuaMissionRuntime::Call(std::string_view,std::span<const ScriptValue>)const{ScriptResult r;r.message="Lua 5.4 mission runtime is disabled; configure with XWE_ENABLE_LUA54=ON";return r;}
}

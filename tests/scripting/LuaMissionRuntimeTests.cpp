#include "XWe/Scripting/LuaMissionRuntime.hpp"
#include "XWe/Scripting/LuaMissionCompiler.hpp"
#include "XWe/Scripting/MissionNativeBindings.hpp"
#include "XWe/Scripting/MissionScriptDispatcher.hpp"
#include <array>
#include <cstdint>
#include <string>

int main() {
    using namespace XWe::Scripting;
    NativeRegistry registry;
    MissionNativeBindings missionBindings;
    if(!missionBindings.RegisterAll(registry)) return 1;

    MissionScriptDispatcher* dispatcherPtr=nullptr;
    if(!registry.Register("Game.EnqueueObjective", [&dispatcherPtr](std::span<const ScriptValue> args)->ScriptValue {
        if(!args.empty()||!dispatcherPtr) return false;
        return dispatcherPtr->Enqueue("OnObjectiveComplete");
    })) return 2;

    const std::array<std::string_view,7> allAllowed{
        "Mission.SetCounter","Mission.GetCounter","Mission.SetFlag",
        "Mission.GetFlag","Mission.CompleteObjective","Mission.ObjectiveComplete",
        "Game.EnqueueObjective"
    };
    LuaMissionRuntime runtime(registry,allAllowed);
    if(!runtime.IsReady()) return 3;
    runtime.SetMissionId("mission.lua.smoke");

    const std::string source=R"lua(
local moduleVersion = 1
function OnMissionStart()
    local sum = 0
    for i = 1, 4 do
        sum = sum + i
    end
    if sum == 10 then
        Mission.SetCounter("enemies", sum)
    else
        Mission.SetCounter("enemies", 0)
    end

    local n = 0
    while n < 3 do
        n = n + 1
    end
    Mission.SetFlag("loop_ok", n == 3)
    Game.EnqueueObjective()
end

function OnObjectiveComplete()
    Mission.CompleteObjective("reach_checkpoint")
    return 42
end

function CheckSandbox()
    return io == nil and os == nil and debug == nil and package == nil
end
)lua";
    std::string compileError;
    auto bytecode=LuaMissionCompiler{}.CompileToLuaBytecode(source,compileError);
    if(bytecode.empty()||!compileError.empty()) return 4;
    auto loaded=runtime.Execute(std::string_view(reinterpret_cast<const char*>(bytecode.data()),bytecode.size()));
    if(!loaded.success) return 5;

    MissionScriptDispatcher dispatcher(runtime,8);
    dispatcherPtr=&dispatcher;
    if(!dispatcher.Bind("OnMissionStart","OnMissionStart")) return 5;
    if(!dispatcher.Bind("OnObjectiveComplete","OnObjectiveComplete")) return 6;
    if(dispatcher.Bind("bad.event","OnMissionStart")) return 7;
    if(!dispatcher.Enqueue("OnMissionStart")||dispatcher.Pending()!=1) return 8;
    auto events=dispatcher.Drain(2);
    if(events.size()!=2||dispatcher.Pending()!=0) return 9;
    if(!events[0].result.success||!events[1].result.success) return 10;

    auto count=registry.Invoke("Mission.GetCounter",std::array<ScriptValue,1>{std::string("enemies")});
    if(!std::holds_alternative<std::int64_t>(count)||std::get<std::int64_t>(count)!=10) return 11;
    auto flag=registry.Invoke("Mission.GetFlag",std::array<ScriptValue,1>{std::string("loop_ok")});
    if(!std::holds_alternative<bool>(flag)||!std::get<bool>(flag)) return 12;
    auto complete=registry.Invoke("Mission.ObjectiveComplete",std::array<ScriptValue,1>{std::string("reach_checkpoint")});
    if(!std::holds_alternative<bool>(complete)||!std::get<bool>(complete)) return 13;

    auto sandbox=runtime.Call("CheckSandbox");
    if(!sandbox.success||!std::holds_alternative<bool>(sandbox.returnValue)||!std::get<bool>(sandbox.returnValue)) return 14;
    auto missing=runtime.Call("MissingMissionCallback");
    if(missing.success) return 15;
    auto syntax=runtime.Execute("function broken(\n");
    if(syntax.success||syntax.message.empty()) return 16;
    auto budget=runtime.Execute("while true do end");
    if(budget.success||budget.message.find("instruction budget")==std::string::npos) return 17;
    LuaMissionRuntime deniedRuntime(registry);
    if(!deniedRuntime.IsReady()) return 18;
    auto deniedLoad=deniedRuntime.Execute("function TryNative() Mission.SetFlag('denied', true) end");
    if(!deniedLoad.success) return 19;
    auto deniedCall=deniedRuntime.Call("TryNative");
    if(deniedCall.success) return 20;
    return 0;
}

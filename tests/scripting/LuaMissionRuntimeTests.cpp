#include "XWe/Scripting/LuaMissionRuntime.hpp"
#include "XWe/Scripting/MissionNativeBindings.hpp"
#include <cstdint>
#include <string>

int main() {
    using namespace XWe::Scripting;
    NativeRegistry registry;
    MissionNativeBindings missionBindings;
    if(!missionBindings.RegisterAll(registry)) return 1;

    LuaMissionRuntime runtime(registry);
    if(!runtime.IsReady()) return 2;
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
end

function OnObjectiveComplete()
    Mission.CompleteObjective("reach_checkpoint")
    return 42
end

function CheckSandbox()
    return io == nil and os == nil and debug == nil and package == nil
end
)lua";
    auto loaded=runtime.Execute(source);
    if(!loaded.success) return 3;
    auto started=runtime.Call("OnMissionStart");
    if(!started.success) return 4;
    auto count=registry.Invoke("Mission.GetCounter",std::array<ScriptValue,1>{std::string("enemies")});
    if(!std::holds_alternative<std::int64_t>(count)||std::get<std::int64_t>(count)!=10) return 5;
    auto flag=registry.Invoke("Mission.GetFlag",std::array<ScriptValue,1>{std::string("loop_ok")});
    if(!std::holds_alternative<bool>(flag)||!std::get<bool>(flag)) return 6;

    auto objective=runtime.Call("OnObjectiveComplete");
    if(!objective.success||!std::holds_alternative<std::int64_t>(objective.returnValue)||std::get<std::int64_t>(objective.returnValue)!=42) return 7;
    auto complete=registry.Invoke("Mission.ObjectiveComplete",std::array<ScriptValue,1>{std::string("reach_checkpoint")});
    if(!std::holds_alternative<bool>(complete)||!std::get<bool>(complete)) return 8;

    auto sandbox=runtime.Call("CheckSandbox");
    if(!sandbox.success||!std::holds_alternative<bool>(sandbox.returnValue)||!std::get<bool>(sandbox.returnValue)) return 9;

    auto missing=runtime.Call("MissingMissionCallback");
    if(missing.success) return 10;
    auto syntax=runtime.Execute("function broken(\n");
    if(syntax.success||syntax.message.empty()) return 11;
    return 0;
}

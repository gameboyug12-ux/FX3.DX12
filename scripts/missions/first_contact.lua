-- GameNull / XWe 0.6.0 mission callback sample.
-- The host must explicitly allowlist the Mission.* functions used below.

local initialHostiles = 3

function OnMissionStart()
    Mission.SetCounter("hostiles_remaining", initialHostiles)
    Mission.SetFlag("checkpoint_reached", false)
    Mission.SetFlag("mission_failed", false)
end

function OnObjectiveComplete(objectiveId)
    if objectiveId == "obj.reach" then
        Mission.SetFlag("checkpoint_reached", true)
    elseif objectiveId == "obj.secure" then
        Mission.SetCounter("hostiles_remaining", 0)
    end
end

function OnMissionFailed(reason)
    Mission.SetFlag("mission_failed", true)
    Mission.SetLabel("failure_reason", reason or "unknown")
end

function OnMissionComplete()
    return Mission.GetFlag("checkpoint_reached")
        and Mission.GetCounter("hostiles_remaining") == 0
        and not Mission.GetFlag("mission_failed")
end

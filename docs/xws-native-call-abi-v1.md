# XWS Native Calls — Engine API Contract v1

Status: **partially implemented contract**. XWe has an XWS compiler/XWB v1 VM and a name-based `NativeRegistry`; Lua 5.4 mission scripts can call explicitly allowlisted registry functions through `LuaMissionRuntime`. `MissionScriptDispatcher` provides a bounded callback queue. The proposed stable C ABI, XML capability verification, and automatic package-to-runtime binding are not yet implemented.

## Security model

- XWS bytecode may invoke only engine-registered native IDs explicitly allowlisted by the active mission package.
- No arbitrary DLL loading, OS command execution, raw function pointers, symbol-name lookup, or unrestricted filesystem/network access from scripts.
- Resolve calls by stable ID + ABI version, never by a user-provided DLL path or address.
- Validate argument count/types/ranges, UTF-8 length, handles and capability scope at dispatch.
- Native calls return a typed result/status; errors must not unwind across the VM/native boundary.
- Execute gameplay mutations on the engine/game thread. Async work must return opaque request handles and complete via queued events.
- Package declares minimum native ABI version and requested capabilities; host policy may deny them.

## Proposed XML

```xml
<FX3MissionPackage version="1" packageId="campaign.demo" name="Demo">
  <NativeApi abi="1">
    <Require id="xwe.mission.objective.set_state" version="1"
             capability="mission.objective.write"/>
    <Require id="xwe.mission.event.emit" version="1"
             capability="mission.event.emit"/>
  </NativeApi>
  <Scripts>
    <Script id="script.start" language="XWS" compiled="true"
            artifact="scripts/start.xwb" entryPoint="OnMissionStart"/>
  </Scripts>
  <Missions>
    <Mission id="mission.demo" name="Demo">
      <ScriptRefs><ScriptRef scriptId="script.start" event="OnMissionStart"/></ScriptRefs>
      <Objectives><Objective id="obj.alpha" type="reach"/></Objectives>
    </Mission>
  </Missions>
</FX3MissionPackage>
```

## Proposed native IDs (registry contract)

| Native ID | Typed arguments | Effect |
|---|---|---|
| `xwe.mission.objective.set_state` | mission/objective handle, enum state | Requests objective state transition; host validates current state |
| `xwe.mission.event.emit` | event ID, bounded typed payload | Enqueues a gameplay event; never recursively dispatches scripts |
| `xwe.mission.get_state` | mission handle | Returns read-only mission state snapshot |
| `xwe.world.get_entity` | stable entity ID | Returns validated opaque entity handle or NOT_FOUND |
| `xwe.world.entity.is_valid` | entity handle | Read-only validity query |

These identifiers remain proposed contracts, not built-in exports. The implemented Lua bridge currently exposes host-registered names (for example `Mission.SetFlag` and `Mission.CompleteObjective`) only when explicitly allowlisted by the host. A stable C ABI should use fixed-width POD structs, explicit ABI/version fields, caller-owned buffers with size negotiation, opaque handles, and status codes (OK, INVALID_ARGUMENT, DENIED, NOT_FOUND, ABI_MISMATCH, INTERNAL_ERROR).

## Implementation gates

1. Define C-compatible public header and ABI/version handshake.
2. Add native registry with capability policy and deterministic ID mapping.
3. Implement .xwb verifier (bounds, instruction limits, stack validation, imports).
4. Bind VM import table to registered IDs; reject unknown imports at load.
5. Add event queue, reentrancy guard, quotas/time budget and cancellation.
6. Add unit/fuzz tests for malformed bytecode, arguments, denied capabilities and stale handles.
7. Only then change XML validator to verify registry/signatures against an engine manifest and mark runtime integration complete.

Never treat the XML declaration as proof that a native exists or that an artifact is safe.

## Presentation / cinematic extension

The presentation-native proposal is documented separately in [XWS Mission Presentation & Cinematic Native API v1](xws-presentation-cinematic-api-v1.md). It proposes asynchronous animation/cutscene requests, opaque playback handles and yield/resume semantics. Those native IDs are also **not registered or executable in the current branch**; sequence assets should own camera, animation, audio and subtitle tracks, while mission scripts orchestrate timing and gameplay outcomes.

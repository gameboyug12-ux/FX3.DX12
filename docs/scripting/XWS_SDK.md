# XWS scripting SDK

XWS source files use the `.xws` extension and compile to portable, versioned XWB bytecode (`.xwb`). Runtime execution is performed by the XWS VM; scripts call engine functionality through explicitly registered native functions.

## Engine integration

Link against `xwe_script` and include:

- `XWe/Scripting/EngineScriptSDK.hpp`
- `XWe/Scripting/NativeRegistry.hpp`

Register engine APIs under stable script-facing names. Keep callbacks narrow, validate argument types/counts, and enforce game-thread requirements inside the engine native implementation.

```cpp
#include "XWe/Scripting/EngineScriptSDK.hpp"

using namespace XWe::Scripting;

NativeRegistry natives;
natives.Register("Mission.Start", [](std::span<const ScriptValue> args) -> ScriptValue {
    if (!args.empty()) throw std::runtime_error("Mission.Start takes no arguments");
    // Dispatch to the engine's mission service here.
    return {};
});

EngineScriptSDK sdk(natives);
std::string compileError;
auto bytecode = sdk.CompileToXwb(sourceText, compileError);
if (bytecode.empty()) {
    // Report compileError to the editor/build log.
}
else {
    // Save bytecode to disk as .xwb; at runtime load bytes and call:
    auto result = sdk.ExecuteXwb(bytecode);
}
```

## Supported source subset (initial compiler)

- `let name = literal;` local declaration/assignment
- `native Namespace.Function(arg1, arg2);` synchronous native call
- Local variables and literals as native arguments
- Literals: quoted strings (basic escapes), booleans, null, signed integers and floating point
- `//` line comments

This first compiler version intentionally does not implement arithmetic expressions, conditionals, loops, user-defined functions, async/events, imports, or debugging symbols. It emits source line numbers per instruction for VM error reporting. `ScriptRuntime::Execute` remains as a compatibility facade, but it now routes source through the same compiler and VM. New engine integrations should use `EngineScriptSDK` to compile/save XWB artifacts and execute precompiled bytecode.

## XWB binary format v1

Little-endian, with a fixed header:

- 4-byte magic `XWB\0`
- uint16 format version (1)
- uint16 reserved
- uint32 local count
- uint32 constant count
- uint32 instruction count

Constants are tagged variant values (null, bool, int64, double, UTF-8 string). Instructions contain opcode byte, uint32 operand, uint32 argument count and uint32 source line. Deserialization rejects unknown tags/opcodes, truncated payloads, unreasonable table sizes and trailing data. VM execution has configurable instruction, local and native-argument limits.

## Build and smoke test

The engine build produces `xwe_script.lib` by default (`xwe_script.dll` when `XWE_BUILD_STATIC_ENGINE=OFF`). Lua mission support is enabled by default and adds `xwe_lua54`, `xwe_lua_mission` and `xwe_lua_mission_sdk` static archives. The SDK package installs the scripting headers and Lua 5.4 C headers. Configure with:

```powershell
-DXWE_BUILD_SCRIPT_TESTS=ON
```

Then build `xwe_script` and `xwe_script_smoke`, and run CTest. Windows/MSVC validation must be performed on a Windows x64 machine with the repository's DXC prerequisite.


## Lua 5.4 mission runtime

XWe 0.6.0 also ships a real Lua 5.4.8 mission runtime. This is separate from
the compact XWS language and its XWB VM:

- `.xws` → XWS compiler → `.xwb` → XWS VM.
- `.lua` → Lua 5.4 compiler → `.luac` → Lua 5.4 mission runtime.

The Lua runtime is built by default with `XWE_ENABLE_LUA54=ON` and statically
links the upstream Lua 5.4.8 C library. `LuaMissionCompiler::CompileToLuaBytecode`
compiles source into a Lua binary chunk; `LuaMissionRuntime::Execute` accepts
source text or a compiled Lua chunk. The runtime keeps one Lua state alive so
callbacks declared by a loaded script can be called later:

```cpp
#include "XWe/Scripting/LuaMissionCompiler.hpp"
#include "XWe/Scripting/LuaMissionRuntime.hpp"
#include "XWe/Scripting/MissionNativeBindings.hpp"
#include "XWe/Scripting/MissionScriptDispatcher.hpp"

using namespace XWe::Scripting;
NativeRegistry registry;
MissionNativeBindings missionBindings;
missionBindings.RegisterAll(registry);

const std::string_view allowed[] = {
    "Mission.SetFlag", "Mission.GetFlag",
    "Mission.SetCounter", "Mission.GetCounter",
    "Mission.CompleteObjective", "Mission.ObjectiveComplete"
};
LuaMissionRuntime runtime(registry, allowed);
std::string error;
auto bytecode = LuaMissionCompiler{}.CompileToLuaBytecode(luaSource, error);
runtime.SetMissionId("mission.first_contact");
runtime.Execute(std::string_view(
    reinterpret_cast<const char*>(bytecode.data()), bytecode.size()));

MissionScriptDispatcher events(runtime);
events.Bind("OnMissionStart", "OnMissionStart");
events.Bind("OnObjectiveComplete", "OnObjectiveComplete");
events.Enqueue("OnMissionStart");
auto results = events.Drain();
```

A mission script can define normal Lua 5.4 callbacks:

```lua
local hostiles = 3

function OnMissionStart()
    Mission.SetCounter("hostiles_remaining", hostiles)
    Mission.SetFlag("checkpoint_reached", false)
end

function OnObjectiveComplete(objectiveId)
    if objectiveId == "obj.reach" then
        Mission.SetFlag("checkpoint_reached", true)
    end
end
```

### Sandbox and execution policy

The mission state opens only base, table, string, math and UTF-8
libraries. It removes `io`, `os`, `package`, `debug`, `dofile`,
`loadfile`, `load`, `require` and `collectgarbage`. Lua state allocations
are capped at 64 MiB. Each chunk/callback has a 1,000,000-instruction budget,
and native calls accept at most 64 scalar arguments (nil, boolean, number or
string; strings are limited to 1 MiB).

Native exposure is deny-by-default: the host passes an explicit list of
registered native names to `LuaMissionRuntime`. Only those functions are
installed in the Lua environment. A failed native call returns `nil, error`;
C++ exceptions are contained at the bridge boundary.

`MissionScriptDispatcher` maps game-owned event names to Lua callback names.
It uses a bounded queue (default 256), dispatches on the game thread, and
drains callbacks without recursive dispatch. Callbacks can enqueue follow-up
events which are processed by a later queue iteration.

Lua 5.4 binary chunks are version/build/target sensitive. Build mission
bytecode with the same Lua 5.4.8 toolchain configuration as the target game;
keep source `.lua` files in the project for rebuilds and diagnostics.

### Remaining integration work

The runtime, compiler, native bridge and event dispatcher are implemented.
The `.fx3missions.xml` package parser is not yet wired to automatically resolve
script artifacts, verify XML `NativeApi` declarations against the allowlist,
or bind `ScriptRefs` at load time. The game/host currently reads package
metadata and calls the runtime/dispatcher APIs explicitly. XWS `.xwb` and Lua
`.luac` remain distinct artifact formats.

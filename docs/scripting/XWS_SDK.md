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

The engine build produces `xwe_script.dll` with the SDK exports. Configure with:

```powershell
-DXWE_BUILD_SCRIPT_TESTS=ON
```

Then build `xwe_script` and `xwe_script_smoke`, and run CTest. Windows/MSVC validation must be performed on a Windows x64 machine with the repository's DXC prerequisite.

"""ctypes bindings for XWe custom Lua-like mission language.

Not upstream Lua 5.x: this loads FX3's own xwe_script_c ABI and compiles the
currently supported Lua-like subset into XWB bytecode.
"""
from __future__ import annotations

from xwe_ctypes import (
    MissionVM, CChar, CUChar, CShort, CUShort, CInt, CUInt,
    CLongLong, CULongLong, CFloat, CDouble, CBool, CCarry,
    CIntPtr, CUIntPtr, ScriptValue, ScriptBuffer,
)


class LuaState(MissionVM):
    """Facade for the engine-owned custom Lua-like VM.

    compile() returns XWB; execute() runs XWB; dostring() compiles and runs.
    """
    def dostring(self, source: str):
        return self.compile_execute(source)

    def loadstring(self, source: str) -> bytes:
        """Compile supported custom source to XWB, not Lua bytecode."""
        return self.compile(source)


LuaVM = LuaState
State = LuaState

__all__ = [
    "LuaState", "LuaVM", "State", "MissionVM", "ScriptValue", "ScriptBuffer",
    "CChar", "CUChar", "CShort", "CUShort", "CInt", "CUInt",
    "CLongLong", "CULongLong", "CFloat", "CDouble", "CBool", "CCarry",
    "CIntPtr", "CUIntPtr",
]

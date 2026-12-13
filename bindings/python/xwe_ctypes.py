"""ctypes bindings for FX3/XWe mission-script C ABI. Python 3.9+."""
from __future__ import annotations
import ctypes as C
import os
from pathlib import Path

class CChar(C.c_int8): pass
class CUChar(C.c_uint8): pass
class CShort(C.c_int16): pass
class CUShort(C.c_uint16): pass
class CInt(C.c_int32): pass
class CUInt(C.c_uint32): pass
class CLongLong(C.c_int64): pass
class CULongLong(C.c_uint64): pass
class CFloat(C.c_float): pass
class CDouble(C.c_double): pass
class CBool(C.c_uint8): pass
class CCarry(C.c_uint8): pass
class CIntPtr(C.c_ssize_t): pass
class CUIntPtr(C.c_size_t): pass

class ScriptValue(C.Structure):
    _fields_=[("type",C.c_int),("boolean_value",C.c_int),("int64_value",C.c_int64),
              ("double_value",C.c_double),("string_data",C.c_char_p),("string_size",C.c_size_t)]
class ScriptBuffer(C.Structure):
    _fields_=[("data",C.POINTER(C.c_uint8)),("size",C.c_size_t)]
NativeCallback=C.CFUNCTYPE(C.c_int,C.c_void_p,C.POINTER(ScriptValue),C.c_size_t,C.POINTER(ScriptValue))

def _load(path=None):
    if path is None:
        names=("xwe_script_c.dll",) if os.name=="nt" else (("libxwe_script_c.dylib",) if os.uname().sysname=="Darwin" else ("libxwe_script_c.so",))
        path=next((str(Path(p)/n) for p in (Path.cwd(),Path.cwd()/"build",Path(__file__).parent) for n in names if (Path(p)/n).exists()),names[0])
    lib=C.CDLL(str(path))
    lib.xwe_script_create.restype=C.c_void_p
    lib.xwe_script_destroy.argtypes=[C.c_void_p]
    lib.xwe_script_compile_lua_subset.argtypes=[C.c_void_p,C.c_char_p,C.c_size_t,C.POINTER(ScriptBuffer),C.c_char_p,C.c_size_t];lib.xwe_script_compile_lua_subset.restype=C.c_int
    lib.xwe_script_execute_xwb.argtypes=[C.c_void_p,C.POINTER(C.c_uint8),C.c_size_t,C.POINTER(ScriptValue),C.c_char_p,C.c_size_t];lib.xwe_script_execute_xwb.restype=C.c_int
    lib.xwe_script_buffer_free.argtypes=[C.POINTER(ScriptBuffer)]
    lib.xwe_script_register_native.argtypes=[C.c_void_p,C.c_char_p,NativeCallback,C.c_void_p];lib.xwe_script_register_native.restype=C.c_int
    return lib

class MissionVM:
    def __init__(self,dll=None):
        self.lib=_load(dll);self.ctx=self.lib.xwe_script_create()
        if not self.ctx: raise RuntimeError("xwe_script_create failed")
        self._callbacks=[]
    def close(self):
        if self.ctx:self.lib.xwe_script_destroy(self.ctx);self.ctx=None
    def compile(self,source:str)->bytes:
        raw=source.encode("utf-8");buf=ScriptBuffer();err=C.create_string_buffer(2048)
        ok=self.lib.xwe_script_compile_lua_subset(self.ctx,raw,len(raw),C.byref(buf),err,len(err))
        if not ok:raise RuntimeError(err.value.decode("utf-8","replace"))
        try:return C.string_at(buf.data,buf.size)
        finally:self.lib.xwe_script_buffer_free(C.byref(buf))
    def execute(self,bytecode:bytes):
        raw=(C.c_uint8*len(bytecode)).from_buffer_copy(bytecode);out=ScriptValue();err=C.create_string_buffer(2048)
        if not self.lib.xwe_script_execute_xwb(self.ctx,raw,len(raw),C.byref(out),err,len(err)):raise RuntimeError(err.value.decode("utf-8","replace"))
        if out.type==0:return None
        if out.type==1:return bool(out.boolean_value)
        if out.type==2:return int(out.int64_value)
        if out.type==3:return float(out.double_value)
        if out.type==4:return C.string_at(out.string_data,out.string_size).decode("utf-8")
        raise RuntimeError(f"Unknown ScriptValue type {out.type}")
    def compile_execute(self,source:str):return self.execute(self.compile(source))
    def register_native(self,name,callback):
        # Python callback receives (user_data, list[primitive]) and returns primitive/None.
        def bridge(_userdata,args,count,out):
            try:
                values=[]
                for i in range(count):
                    v=args[i]
                    values.append(None if v.type==0 else bool(v.boolean_value) if v.type==1 else int(v.int64_value) if v.type==2 else float(v.double_value) if v.type==3 else C.string_at(v.string_data,v.string_size).decode("utf-8"))
                result=callback(None,values);out[0]=ScriptValue()
                if result is None:out[0].type=0
                elif isinstance(result,bool):out[0].type=1;out[0].boolean_value=int(result)
                elif isinstance(result,int):out[0].type=2;out[0].int64_value=result
                elif isinstance(result,float):out[0].type=3;out[0].double_value=result
                elif isinstance(result,str):
                    # Callback output string must remain alive through native conversion; retain encoded bytes.
                    data=result.encode();self._callbacks.append(data);out[0].type=4;out[0].string_data=data;out[0].string_size=len(data)
                else:raise TypeError("native return must be None/bool/int/float/str")
                return 1
            except Exception:return 0
        cb=NativeCallback(bridge);self._callbacks.append(cb)
        if not self.lib.xwe_script_register_native(self.ctx,name.encode(),cb,None):raise RuntimeError("native registration failed")
    def __enter__(self):return self
    def __exit__(self,*_):self.close()

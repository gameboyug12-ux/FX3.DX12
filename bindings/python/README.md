# XWe mission scripting ctypes

`xwe_ctypes.py` wraps `xwe_script_c` using Python's standard-library `ctypes`. It exposes fixed-width C aliases (`CChar`, `CInt`, `CUInt`, `CFloat`, `CDouble`, `CCarry`, etc.), `MissionVM.compile`, `execute`, `compile_execute`, and callback registration. Load the built shared library by passing its path to `MissionVM(path)`.

The C ABI is the contract; ctypes aliases are fixed-width and avoid platform-dependent C `long` assumptions. Callback objects are retained by the wrapper to prevent garbage collection while registered.

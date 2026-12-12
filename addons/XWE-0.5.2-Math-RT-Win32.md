# XWE 0.5.2 Math RT + Win32 Add-on

This package is committed as a self-contained add-on based on `release/0.5.1`.

## Included
- Fixed-capacity register VM with x86-inspired arithmetic opcodes and bounded instruction budget.
- Minimal arithmetic expression compiler with precedence.
- Windows QPC-based periodic soft/firm real-time task runner and deadline/execution-duration counters.
- Native Win32 editor shell and CMake build definitions.
- Integration notes and portable VM test.

## Validation / limits
The portable Math VM and test were compiled with GCC 14.2/CMake and the test passed. Win32 editor and Windows scheduler have not been compiled or run on Windows. This is soft/firm RT instrumentation, not hard real-time guarantees. Editor Compile/Run is not yet connected to VM execution.

The archive is isolated under `xwe052/`; it does not overwrite FX3.DX12 root CMake/editor targets. Further engine/editor integration remains a follow-up.

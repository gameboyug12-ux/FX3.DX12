# XWe ABI and opt-in DLL modules

## Stable boundary
`include/XWe/ABI.h` is the C-compatible, versioned plugin boundary (ABI v1).
It uses fixed-width integers, opaque context pointers, UTF-8 strings and
size-versioned structures. No STL containers, C++ exceptions, RTTI-dependent
objects, or allocator-owned C++ values cross the DLL boundary.

A module exports exactly the entry point named `XWeGetModuleABI`, returning a
static `XWeAbiModule` descriptor. The host checks `struct_size` and
`abi_version` before calling callbacks. `initialize` receives host service
callbacks; `shutdown` is called before `destroy`. The module owns its
context and destroys it in its destroy callback.

The existing `XWe/SDK/EngineSDK.hpp` C++ interface and `XWe/SDK/CApi.h`
remain supported for in-tree SDK consumers. They are ABI v1 legacy interfaces;
for independently compiled third-party DLLs prefer `ABI.h` because it avoids
compiler/STL ABI coupling.

## Export example (C++)
```cpp
#include "XWe/ABI.h"
#include <new>
struct State { /* module state */ };
static int32_t XWE_ABI_CALL init(void*, const XWeAbiHost*, char*, size_t) { return 1; }
static void XWE_ABI_CALL stop(void*) {}
static void XWE_ABI_CALL destroy(void* p) { delete static_cast<State*>(p); }
static const XWeAbiModule descriptor = {
  sizeof(XWeAbiModule), XWE_ABI_VERSION, "sample", "1.0.0", "local",
  new State{}, init, stop, destroy
};
extern "C" XWE_ABI_EXPORT const XWeAbiModule* XWE_ABI_CALL XWeGetModuleABI(void) {
  return &descriptor;
}
```
For production, avoid static dynamic allocation in a descriptor initializer; use a
module-owned static state or factory/context arrangement appropriate to its lifecycle.

## Optional DLL CMake helper
`cmake/XWeExternalModules.cmake` provides `xwe_add_external_module()`.
It is opt-in and defaults OFF, so external module sources are not compiled as
part of the engine's normal CMake build. Enable with
`-DXWE_BUILD_EXTERNAL_MODULES=ON` in the project that includes the helper.
Artifacts go to `build/engine/modules` (Windows `.dll`, Unix module suffix).

This helper is deliberately separate from root engine targets: it does not
silently glob `include/` or `src/` and compile arbitrary files, and modules
must be explicitly registered with their source list and dependencies.

## Validation status
Header and CMake helper are committed as source-level ABI contract. No Windows
MSVC DLL build, export-table inspection, ABI compatibility test, or load/unload
runtime test was run in this environment.

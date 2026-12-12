# Production readiness matrix

**Branch:** `release/0.5.7_s`  
**Assessment:** Experimental / pre-production. No blanket production-ready claim is authorized by this matrix.

The matrix is intentionally conservative. “Evidence required” is a release gate, not an assertion that evidence exists.

| Area | Current documented state | Required evidence / exit criteria | Status |
|---|---|---|---|
| Windows x64 build | Windows/MSVC/DXC validation is explicitly pending in branch documentation | Clean configure and Release build on supported VS/SDK/DXC matrix; archived logs | Not validated |
| Shader pipeline | Hybrid deferred DXR library target upgraded to `lib_6_5` to accommodate GeometryIndex; DXC build is still unverified | Compile all shader libraries with selected DXC, validate DXIL, verify runtime DXR tier/capability gating and shader smoke | Code fix committed; validation pending |
| DX12 device lifecycle | Renderer/engine APIs exist; full production fault coverage not established | Resize, device removed/reset, allocation failure, shutdown and recreation tests | Evidence missing |
| GPU synchronization | Fence/queue synchronization described in earlier renderer milestone | Audit resource lifetime, queue ownership, fences and descriptor reuse under stress | Evidence missing |
| DXR | Validation pipeline/facade documented; editor viewport integration incomplete | Hardware capability matrix, fallback behavior, SBT/AS lifetime tests, real scene integration | Partial / not production |
| Scene editor | Versioned scene document workflow; actor/transform persistence | Round-trip tests, malformed-file tests, renderer integration, undo/redo policy and recovery | Partial |
| XWTX v1 | Native 32-byte header and RGBA8 payload; asset smoke now checks save/load byte-exact round-trip and truncated-header rejection/output reset | Expand malformed corpus, run tests on CI, verify upload/runtime path and sanitizer results | Basic regression smoke added; qualification pending |
| XWTX v2 / BC7 | Converter workflow described in prior branch context; runtime BC7 reader integration not evidenced in branch README | Format spec, decoder/loader, GPU upload, mip validation and round-trip tests | Not production until integrated |
| Spatial FXAA | Shader integration documented | Image corpus, edge cases, GPU capture, temporal stability and performance measurements | Validation pending |
| Animation / Euphoria-style simulation | Controller, active-ragdoll and biomechanics prototypes documented elsewhere | Deterministic/stability tests, contacts, constraints, recovery, bounded energy and performance validation | Experimental |
| Asset pipeline | OBJ/PNG/conversion tools exist in scope | Strict parsing, limits, diagnostics, reproducible outputs and CI fixtures | Partial |
| Automated tests | Smoke tests exist in some areas; complete coverage not established | CTest/Python tests on CI; failures block release; test report archived | Evidence missing |
| Packaging | Dependency/build instructions exist | Clean-machine install/uninstall, licenses/notices, symbols, version metadata and checksums | Evidence missing |
| API stability | Public headers/C ABI are present | Versioned ABI policy, compatibility tests and deprecation process | Not formalized |
| Performance | No validated baseline included here | Repeatable benchmark scenes, GPU/CPU timings, memory budgets and regression thresholds | Evidence missing |
| Security | Input formats and CLI accept external data | Fuzzing, size limits, path handling, dependency audit and documented threat model | Evidence missing |

## Release decision

A release owner must link evidence for every applicable gate and explicitly accept any non-blocking known issue. “Works on my machine” and successful compilation alone are not sufficient.

A release must not be labelled **Production** while:
- the supported Windows build is not reproducibly green;
- shaders fail compilation/validation for the declared shader model;
- critical GPU resource lifetime or device-loss paths are untested;
- external asset parsing can cause unchecked overflow, out-of-bounds access or unbounded allocation;
- no release test report and known-limitations list are published.

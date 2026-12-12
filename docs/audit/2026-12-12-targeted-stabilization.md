# FX3.DX12 targeted stabilization audit — 2026-12-12

Branch: `feature/fx3-audit-stabilization` (based on `game0-src`)

## Fixed in this pass

- **MetaCatalog XML:** root `kind`/`id` attributes were not copied into the field map, so the shipped `assets/meta/*.meta` XML records were rejected as missing required fields. Root attributes are now retained, attribute whitespace is accepted, duplicate chunk coordinates are rejected, and meta conversions validate ranges and avoid partially mutating output objects.
- **Ammo profiles:** tier-specific factory wrappers now use the actual six-tier profiles; generic `XWesAmmo` instances preserve caller-supplied .meta multipliers rather than silently replacing them with defaults. Invalid/non-finite multipliers are rejected. Inventory addition checks integer overflow transactionally.
- **Armor meta parsing:** malformed vectors with extra components and out-of-range/overflowing levels are rejected rather than silently accepted or throwing out of the bool-returning parser.
- **World streaming lifecycle:** scene shutdown detaches resident asset collections under lock and calls host release callbacks outside the lock; runtime ownership is moved out before callbacks to reduce re-entrancy hazards. Duplicate chunk coordinates are rejected.
- **Win32 storage fallback:** validates destination bounds and heap type before mapping; this synchronous CPU fallback only accepts D3D12 upload-heap buffers (not default/readback heaps).
- **Audio:** fixes a cross-thread stop flag data race and COM apartment balancing; aligns mixer resampling with the actual WASAPI mix rate; detects extensible float output; handles 8/24-bit PCM output; guards invalid bus indices, NaN volume/pitch/distance and validates WAV block alignment.
- **Managed SDK:** CI exposed a helper method in `NativeSdk.cs` stored with literal escaped newline sequences; restored normal C# line breaks so the UTF-8 decoder helper parses as source.
- **Build graph:** audio is now an explicit opt-in module (`XWE_BUILD_AUDIO=OFF` by default for engine/headless builds). Editor creation is skipped with a warning if the required `xwe_dx` target is absent, instead of creating an unresolved link dependency.
- **CI regression:** Windows workflow configures and runs the gameplay/meta smoke test, including loading the repository's real `assets/meta` directory.

## Remaining known limitations / not claimed as complete

- DX12 compute physics is still a small-scene prototype: bounding-sphere approximations for boxes/capsules, O(N²) pair processing, no robust manifold solver/constraints/broadphase. It is not a production rigid-body engine.
- The Win32 storage facade is synchronous and CPU-copy based; it is not asynchronous streaming and cannot write directly into D3D12 default-heap resources without a command-list/copy-queue API.
- DX11/DX12 backend plugin modules currently expose device creation/destruction and device metadata; they are not a complete cross-backend command/rendering abstraction.
- WebGPU backend still depends on a legacy callback ABI compatibility shim for SDKs with newer asynchronous request APIs.
- The audio output implementation is Windows WASAPI only; non-Windows `Initialize` deliberately returns false.
- The resource config reader remains a lightweight hand-written JSON reader rather than a standards-compliant JSON parser.
- Several editor, renderer, animation, and gameplay systems need runtime integration/visual tests beyond smoke tests.

## Validation

The repository runner in this session could not clone GitHub (DNS/network unavailable), and no Windows SDK/D3D12 runtime is present here. Source changes and regression coverage were committed, but **no local CMake build or test execution is claimed**. The updated Windows GitHub Actions workflow is intended to provide the authoritative build/test result when this feature branch is pushed.

# Release checklist

Copy this checklist into the release PR and attach evidence. Do not mark items complete based only on code review.

## Metadata
- [ ] Version/tag:
- [ ] Branch and commit:
- [ ] Release owner:
- [ ] Supported OS / GPU / driver:
- [ ] MSVC, Windows SDK, CMake and DXC versions:
- [ ] CI run URL:

## Build and shaders
- [ ] Clean configure succeeds.
- [ ] Release build succeeds.
- [ ] All required targets built; optional target failures explained.
- [ ] Shader compilation and DXIL validation pass.
- [ ] No unresolved warnings/errors.
- [ ] Build logs attached.

## Runtime
- [ ] D3D12 debug-layer smoke test.
- [ ] Device creation and capability/fallback paths.
- [ ] Resize/minimize/restore.
- [ ] Device removed/reset handling.
- [ ] Repeated scene/asset load and unload.
- [ ] Shutdown and restart.
- [ ] GPU captures reviewed where applicable.

## Assets and editor
- [ ] Valid asset corpus passes.
- [ ] Malformed/truncated/oversized corpus fails safely.
- [ ] Scene save/load round-trip passes.
- [ ] Unsupported features are not silently discarded.
- [ ] Converter output is deterministic or nondeterminism is documented.

## Tests and performance
- [ ] CTest and other automated suites pass.
- [ ] Stress/soak results attached.
- [ ] CPU/GPU/memory benchmarks attached.
- [ ] Regression comparison reviewed.
- [ ] No release-blocking issue remains.

## Delivery
- [ ] Dependency/license notices included.
- [ ] Clean-machine install/run tested.
- [ ] Symbols and build metadata archived.
- [ ] Release notes and known limitations updated.
- [ ] API/ABI changes and migration notes documented.
- [ ] Artifacts checksummed.
- [ ] Final go/no-go decision recorded.

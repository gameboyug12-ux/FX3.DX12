# Release criteria

These are proposed minimum gates for a stable release. The release owner may tighten them, but should not silently weaken them.

## P0 — Correctness and build

- [ ] Configure/build succeeds from a clean checkout on every declared supported configuration.
- [ ] DXC version and shader target are pinned/documented; every shader compiles and validates.
- [ ] No unresolved compiler errors or unexplained warnings in owned code.
- [ ] DX12 debug layer reports no unresolved correctness errors in smoke and stress runs.
- [ ] Resource states, descriptor reuse, fences and object lifetime have documented ownership.
- [ ] Device removed/reset, resize, minimized window, failed allocation and shutdown paths are handled.
- [ ] All required tests pass; no test is silently skipped without a reason.

## P1 — Integration and robustness

- [ ] Scene/asset/runtime paths are integrated rather than demo-only.
- [ ] Input files are validated before allocation or GPU upload.
- [ ] Malformed and truncated inputs fail safely with actionable diagnostics.
- [ ] Editor save/load is round-trip tested and preserves supported fields.
- [ ] Optional features have capability checks and a graceful unsupported path.
- [ ] No known crash, data corruption, leak or GPU hang remains in release scope.

## P2 — Support and delivery

- [ ] Clean-machine install/run documented and tested.
- [ ] Dependencies, licenses, redistribution and notices reviewed.
- [ ] Version, build ID, symbols and release artifacts are reproducible.
- [ ] Performance and memory baselines are published.
- [ ] API compatibility and breaking changes are recorded.
- [ ] Known limitations and workaround list is current.
- [ ] Release checklist approved and evidence linked.

## Suggested stress gates

Tune thresholds to target hardware and workload; do not treat these suggestions as already achieved:
- 30-minute representative rendering soak with no crash, device removal or unbounded memory growth.
- 10,000-step deterministic simulation test where applicable, checking finite state, bounded error and repeatability.
- Repeated resize/minimize/restore and scene load/unload loops.
- Asset corpus including empty, truncated, oversized, malformed, invalid dimensions and valid edge cases.
- Performance regressions compared against a checked-in baseline, with agreed tolerances.

## Labels

- **Experimental:** API and behavior may change; tests incomplete.
- **Preview:** feature integrated, known limitations documented; not guaranteed stable.
- **Stable:** all required release gates pass for a defined support matrix.
- **Production-ready:** stable plus operational diagnostics, support policy, security/robustness evidence and deployment qualification.

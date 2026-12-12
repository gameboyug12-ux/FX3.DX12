# Testing strategy

## Layers

1. **Unit tests:** parsers, math, format headers, bounds checks, state transitions and deterministic helpers.
2. **Contract tests:** public C ABI/API, ownership, null/invalid arguments, version behavior.
3. **Integration tests:** DX12 device/queue/resource creation, shader compilation, asset upload, editor save/load.
4. **Smoke tests:** minimal launch/render/exit paths on qualified hardware and WARP where applicable.
5. **Stress tests:** repeated resize, load/unload, descriptor allocation, device loss and simulation stepping.
6. **Fuzz/negative tests:** untrusted asset/scene files, truncated data, invalid values and extreme dimensions.
7. **Visual tests:** fixed scenes and reference captures; compare with tolerances rather than exact pixels where GPU variation applies.
8. **Performance tests:** repeatable workloads with CPU/GPU timing, memory and frame-time percentiles.

## Required automation

- Run CTest (if configured) and all project-specific test runners in CI.
- Treat failed tests as release blockers unless a documented waiver exists.
- Report skipped tests and reasons.
- Preserve logs, DXC output, GPU/driver metadata and crash dumps.
- Use sanitizers/static analysis for CPU-side components where supported by toolchain.
- Add regression tests for every fixed crash, data corruption or shader validation defect.

## DX12 validation

- Enable the D3D12 debug layer and GPU-based validation in dedicated validation runs (not necessarily every performance run).
- Check resource-state transitions, descriptor validity, command-list/fence lifetime and destruction ordering.
- Test resize and swap-chain recreation.
- Test device removed/reset and fallback behavior.
- Use PIX or equivalent captures for representative frames.

## Simulation validation

For physics/character systems:
- repeat deterministic inputs and compare stable outputs;
- assert all state remains finite;
- track energy/error growth and constraint residuals;
- test impacts at varied mass, velocity and joint integrity;
- test recovery and failure states;
- document simplified collision/contact models and unsupported scenarios.

## Coverage

Coverage percentages alone are not acceptance criteria. Prioritize safety-critical parsing, lifetime, state transitions and error paths. Publish coverage only with tool and configuration specified.

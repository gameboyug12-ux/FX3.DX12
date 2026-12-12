# Performance and soak benchmarks

No performance figures are claimed by this document. Establish a baseline on named hardware before setting release thresholds.

## Workloads

- Startup and shader/pipeline creation.
- Representative scene draw and DXR dispatch.
- Asset conversion, loading and GPU upload.
- Editor open/save and scene iteration.
- Character simulation at target fixed-step rate.
- Repeated scene load/unload and resize.

## Metrics

Record CPU frame time (median, p95, p99), GPU frame time, present latency where available, draw/dispatch counts, memory footprint, VRAM, shader compilation time, asset throughput and simulation step cost.

## Method

- Use Release builds and document debug-layer state.
- Warm up before measurement; repeat runs and report variance.
- Record GPU/driver/OS/compiler, resolution, scene, settings and feature toggles.
- Avoid comparing measurements from different settings or unqualified hardware.
- Retain raw results and scripts alongside summaries.

## Regression policy

Define per-workload tolerances based on measured noise and product goals. A regression should trigger investigation, not automatic optimization that compromises correctness. Separate CPU-bound, GPU-bound, memory-bound and compilation-time regressions.

## Soak

Suggested initial gate: 30-minute representative workload with stable memory, no crash, device removal, invalid GPU access or unbounded resource growth. Extend soak duration for intended long-running deployments. Repeatedly load/unload content and resize windows during a separate stress pass.

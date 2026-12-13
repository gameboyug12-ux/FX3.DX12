# XWe neighborhood asset streaming (0.5.8_s)

`NeighborhoodPlanner` produces a deterministic square neighborhood around the player chunk, ordered by distance, with optional directional prefetch. Feed coordinates to `WorldPartition::RequestLoad`; check state to avoid duplicate requests. Workers perform asynchronous package/file reads and CPU decode. Marshal D3D12 resource creation/copy and residency transitions to the permitted GPU queue with fence-based lifetime tracking.

## 7 GB/s target

`StreamingTarget` provides a configurable decimal-byte target (default 7,000,000,000 B/s) and completed-read telemetry. It is instrumentation, not a throughput guarantee or limiter. Sustained bandwidth depends on NVMe, PCIe topology, queue depth, package layout, decompression, CPU/GPU upload path and cache hit ratio. Never block gameplay waiting for the target: prioritize visible chunks, near-field chunks, then directional prefetch; gracefully degrade when measured bandwidth is lower.

Production policy:
- Independently addressable map chunks/packages; manifests separate from payloads.
- Async batched reads (DirectStorage where genuinely enabled; overlapped-I/O fallback), multiple requests in flight and pooled aligned buffers.
- Track bytes/s, I/O latency percentiles, queue depth, decode/upload time, cache hits and SSD temperature.
- Hysteresis for unload radius; pin visible chunks and fence GPU references before eviction.
- 7 GB/s is an optional high-end tier. Kingston NV3 1TB is specified up to 6,000 MB/s sequential read, so do not promise 7 GB/s sustained; use adaptive budgets and validate on target hardware.

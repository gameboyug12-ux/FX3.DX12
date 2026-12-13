# Error handling and diagnostics

## Principles

- Fail early at subsystem boundaries and return structured error information.
- Do not silently ignore invalid inputs, unsupported features or failed GPU operations.
- Preserve the original HRESULT, DXC diagnostic and failing operation.
- Distinguish recoverable, retryable, unsupported and fatal errors.
- Keep cleanup safe after partial initialization.
- Avoid throwing across C ABI boundaries.

## Recommended error categories

| Category | Examples | Expected response |
|---|---|---|
| Invalid input | Bad scene/texture header, invalid indices | Reject input; report path/offset and reason |
| Unsupported capability | Missing DXR tier/format | Disable feature or use documented fallback |
| Build/tool failure | DXC not found, shader validation fails | Stop build with actionable dependency/command details |
| Device lost | DXGI device removed/reset | Capture reason; release/recreate device if supported |
| Resource exhaustion | CPU/VRAM allocation fails | Return failure; do not continue with invalid handles |
| Internal invariant | Invalid state/ownership | Diagnostic assertion in dev; safe fatal path in release |

## Diagnostics

- Include engine version, commit/build ID and configuration.
- Record adapter, driver and feature tiers when initializing graphics.
- Include HRESULT in hexadecimal and DXC source/line diagnostics.
- Provide optional debug logs and crash dumps with user consent.
- Never claim a fallback succeeded until initialization and a smoke operation confirm it.

## C ABI

- Define ownership and lifetime for every pointer/handle.
- Validate null pointers, sizes and versioned structs.
- Return stable error codes; expose a retrieval API for detailed diagnostics.
- Catch all exceptions inside exported functions.

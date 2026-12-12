# XWe HLSL include library

Shared shader include root: `shaders/IncludeHLSL`.
Use `#include "XWeShader.hlsli"` from stage-specific `.hlsl` files and compile DXC with `-I shaders/IncludeHLSL`.

- `Core`: aliases, shared structures, constant buffers.
- `Math`: safe math helpers.
- `Resources`: texture and sampler declarations.
- `Lighting`: reusable lighting functions.

The aliases are source conveniences, not a C++ ABI guarantee. Validate constant-buffer offsets and sizes against CPU-side layouts. The `row_major` policy must match matrix uploads. The current register convention is DX12-oriented; Vulkan, Xbox GDK and PS5 require backend-specific binding and compiler configuration.

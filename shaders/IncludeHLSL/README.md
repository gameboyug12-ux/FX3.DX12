# IncludeHLSL

Shared XWe shader include root. DXC invocations should add `-I shaders/IncludeHLSL`.
Use `#include "XWeShader.hlsli"` from shaders. Keep stage entry points and signatures in `.hlsl` files; put reusable definitions in `.hlsli` files.

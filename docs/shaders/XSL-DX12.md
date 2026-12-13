# XSL → Direct3D 12 / HLSL frontend (0.5.7_s)

The DX12 source emitter is wired into `xwe_render_abi3` and accepts the following
portable XSL source surface:

- optional `@stage(vertex|pixel|compute)` directive (must match requested Stage)
- optional `@entry(name)` directive (must match Options.entry)
- C-like declarations, function bodies and balanced (), [] and {} delimiters
- type aliases: vec2/3/4 → float2/3/4; ivec2/3/4 → int2/3/4;
  uvec2/3/4 → uint2/3/4; mat2/3/4 → float2x2/3x3/4x4;
  half2/3/4 → min16float2/3/4

The emitter performs token-aware type lowering and emits HLSL source. It does
not yet implement semantic AST/type checking, XSL resource declarations,
automatic stage IO semantics, register/binding allocation, or DXIL compilation.
Use explicit HLSL-compatible declarations and semantics in the body. Binary
output is deliberately rejected; run DXC separately (the CMake engine shader
pipeline already uses DXC).

Example:

```xsl
@stage(vertex)
@entry(VSMain)
struct VSIn { float3 position : POSITION; };
struct VSOut { float4 position : SV_Position; };
VSOut VSMain(VSIn input) {
    VSOut output;
    output.position = float4(input.position, 1.0);
    return output;
}
```

Call `transpile(source, Options{backend=D3D12, stage=Vertex, entry="VSMain"})`.
The annotations are metadata and are removed; HLSL body and explicit semantics
are retained. Malformed delimiters and mismatched annotations fail with a
diagnostic rather than returning a successful result.

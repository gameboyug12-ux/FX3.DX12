# XSL — XWe Shader Language (language v1 proposal)

XSL is a typed, stage-aware shader language with a GLSL/HLSL-family surface syntax.
It is designed to be parsed once into a typed, backend-neutral AST; source text is
never passed through to a target backend as a substitute for lowering.

## Example

```xsl
shader Triangle {
    stage vertex;
    stage pixel;

    struct VSIn {
        float3 position : POSITION;
        float3 color    : COLOR0;
    };

    struct VSOut {
        float4 position : SV_Position;
        float3 color    : COLOR0;
    };

    [binding(0, 0)]
    cbuffer Camera {
        float4x4 viewProjection;
    };

    VSOut VSMain(VSIn input) {
        VSOut output;
        output.position = mul(viewProjection, float4(input.position, 1.0));
        output.color = input.color;
        return output;
    }

    float4 PSMain(VSOut input) : SV_Target0 {
        return float4(input.color, 1.0);
    }
}
```

## Surface language

The v1 grammar deliberately follows HLSL/GLSL conventions while normalizing
metadata through XSL attributes. Keywords are case-sensitive.

- Scalar types: `bool`, `int`, `uint`, `half`, `float`, `double`.
- Vectors: scalar followed by `2`, `3`, or `4` (for example `float3`).
- Matrices: `floatRxC` with dimensions 2..4 (for example `float4x4`).
- Aggregates: `struct`; fixed-size arrays; named functions and entry points.
- Resources: `Texture1D/2D/3D/Cube`, `RWTexture*`, `SamplerState`,
  `StructuredBuffer<T>`, `RWStructuredBuffer<T>`, `ByteAddressBuffer`,
  `RWByteAddressBuffer`.
- Storage: `cbuffer`, `tbuffer`, local variables, function parameters.
- Flow: blocks, if/else, switch, for, while, do/while, break, continue, return.
- Operators: arithmetic, comparison, logical, bitwise, assignment, ternary,
  indexing, member access, function calls, prefix/postfix increment.
- Attributes: `[binding(set,binding)]`, `[location(n)]`, `[numthreads(x,y,z)]`,
  `[stage(vertex|pixel|compute)]`, `[entry]`, `[interpolate(...)]`.
- Semantics: conventional HLSL semantics (`POSITION`, `TEXCOORDn`,
  `SV_Position`, `SV_Targetn`, `SV_DispatchThreadID`) and explicit XSL
  locations are accepted in the AST; backend mapping is target-specific.

## Compilation contract

`XSL source -> lexer -> parser -> AST -> semantic/type checker -> IR -> backend
lowering -> native compiler`

- D3D12: XSL IR -> HLSL 2021-compatible text -> DXC -> DXIL.
- Vulkan: XSL IR -> GLSL 450 or HLSL -> shaderc/glslang/DXC -> SPIR-V.
- Metal: XSL IR -> MSL -> Apple's Metal compiler.
- WebGPU: XSL IR -> WGSL -> WebGPU implementation compiler.

Backend lowering must handle descriptor-set/binding remapping, stage IO, matrix
layout, resource access, intrinsic differences, and target capability checks.
Unsupported features must produce source-located diagnostics, not silent output.

## ABI and compiler API

Compiler options should include target backend, stage, entry point, target profile,
defines, optimization/debug mode, include resolver, and capability profile.
Results include generated source/bytecode, diagnostics (file/line/column), and
reflection (bindings, IO, constant-buffer layout, thread-group size).

## Status / scope

This document defines the intended language contract; it is not a claim that the
repository already contains a complete parser, semantic analyzer, IR or code
generators. Current implementation remains the XSL v0.1 HLSL bridge documented
in `RENDER_ABI3_AND_XSL.md`. Production completion requires staged parser/IR,
golden tests for each backend, and compiler integration. Backend availability is
platform/toolchain gated (Metal requires Apple tooling).

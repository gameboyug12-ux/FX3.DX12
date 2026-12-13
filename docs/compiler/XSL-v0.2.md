# XSL v0.2 — HLSL-like shader language

XSL v0.2 is the source dialect accepted by the current XWe D3D12 transpiler. It is deliberately HLSL-like: declarations, structs, function signatures, expressions, control flow and HLSL semantics are written in familiar C/HLSL syntax. XSL-specific stage/entry directives are removed and selected type aliases are lowered to HLSL.

## Stage and entry

```xsl
@stage(vertex)
@entry(VSMain)

struct VSInput {
    vec3 position : POSITION;
    vec2 uv       : TEXCOORD0;
};

struct VSOutput {
    vec4 position : SV_POSITION;
    vec2 uv       : TEXCOORD0;
};

VSOutput VSMain(VSInput input) {
    VSOutput output;
    output.position = vec4(input.position, 1.0);
    output.uv = input.uv;
    return output;
}
```

Pixel shader:

```xsl
@stage(pixel)
@entry(PSMain)

vec4 PSMain() : SV_Target {
    vec3 albedo = vec3(0.8, 0.25, 0.1);
    return vec4(albedo, 1.0);
}
```

Compute shader:

```xsl
@stage(compute)
@entry(CSMain)

[numthreads(8, 8, 1)]
void CSMain(uint3 dispatchThreadID : SV_DispatchThreadID) {
    // HLSL-like body; resource declarations are authored explicitly.
}
```

## Alias lowering

| XSL spelling | HLSL emitted |
|---|---|
| vec2 / vec3 / vec4 | float2 / float3 / float4 |
| ivec2 / ivec3 / ivec4 | int2 / int3 / int4 |
| uvec2 / uvec3 / uvec4 | uint2 / uint3 / uint4 |
| mat2 / mat3 / mat4 | float2x2 / float3x3 / float4x4 |
| half2 / half3 / half4 | min16float2 / min16float3 / min16float4 |
| texture2D | Texture2D |
| textureCube | TextureCube |
| sampler | SamplerState |

The transpiler currently performs lexical/token lowering rather than full AST semantic analysis. HLSL semantics (POSITION, SV_POSITION, SV_Target, TEXCOORDn), structs, control-flow and resource declarations are carried through as tokens; DXC should be used for authoritative syntax/type validation.

## Transpile XSL to HLSL

```powershell
xwe-shaderc shader.xsl shader.hlsl --language xsl --stage vertex --entry VSMain
```

## Use native HLSL unchanged

Set `--language hlsl`. Source mode copies the input byte-for-byte:

```powershell
xwe-shaderc shader.hlsl shader-copy.hlsl --language hlsl
```

## Compile native HLSL to DXIL using DXC

```powershell
xwe-shaderc shader.hlsl shader.dxil --language hlsl --stage vertex --entry VSMain --compile-dxil --dxc "C:\\Program Files\\LLVM\\bin\\dxc.exe"
```

The DXC path can point to any installed `dxc.exe`; LLVM's generic `llc` is not a substitute for the DirectX Shader Compiler for standard DXIL production. Current CLI DXIL mode accepts native HLSL; XSL lowering remains source-emission mode pending a temporary-file/driver integration.

## Current limitations

- No XSL AST/type checker or semantic validation beyond lexer/delimiter/directive checks.
- No automatic resource register/binding assignment; use explicit HLSL registers and semantics.
- No XSL module/import system or macro expansion.
- The frontend's tokenization means this release is an early dialect prototype, not a fully specified stable language.

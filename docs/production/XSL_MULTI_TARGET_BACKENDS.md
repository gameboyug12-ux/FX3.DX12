# XSL Multi-Target Shading Language — target matrix

XSL is the engine's canonical shader language and IR-facing source dialect. It
borrows familiar constructs from HLSL, GLSL, WGSL and Metal Shading Language,
but does not promise source-level equivalence where target semantics differ.

## Target families and output formats

| XSL target | Native source/format | Toolchain | Notes |
|---|---|---|---|
| Direct3D 11/12 | HLSL / DXBC or DXIL | FXC (legacy), DXC | D3D12 should use DXC/DXIL; DXBC is legacy D3D11 |
| Vulkan | GLSL 450 / SPIR-V, or HLSL / SPIR-V | glslang, shaderc, DXC | Preferred portable Vulkan artifact is SPIR-V |
| OpenGL | GLSL 330–460 | glslang or target compiler | Version/profile and extensions are capability-gated |
| OpenGL ES | GLSL ES 300/310/320 | glslang | Mobile feature subset; precision qualifiers required |
| WebGPU | WGSL | WGSL writer / naga validation | WGSL is emitted, then validated by implementation |
| Apple Metal | MSL | Metal compiler (Apple SDK) | Metal compilation is only available on supported Apple toolchains |
| Sony PlayStation | GNM/GNMX-oriented shader artifacts | Sony SDK compiler | Proprietary SDK, formats, headers and validation; no public generic emitter |
| Xbox | HLSL / DXIL via platform toolchain | Microsoft GDK compiler/toolchain | Platform SDK and feature profile required |
| CPU/reference | XSL IR interpreter (planned) | XSL runtime | Deterministic validation/reference backend |

## Design

`XSL -> lexer -> parser -> typed AST -> semantic validation -> target-neutral IR
    -> target lowering -> native source or binary -> vendor compiler/validator`

The IR must preserve:
- stage and entry point; input/output locations and semantics;
- scalar/vector/matrix types, signedness, precision and layout;
- uniform/constant buffers, sampled/storage textures, samplers and storage buffers;
- resource access qualifiers, binding spaces and descriptor arrays;
- workgroup size, barriers, atomics and memory scopes;
- interpolation, depth, discard, derivatives and subgroup operations;
- capability requirements and target-specific feature diagnostics.

A lowering pass must explicitly reconcile row/column-major matrix conventions,
coordinate systems, clip-space depth, Y orientation, binding namespaces,
texture/sampler separation, storage layouts, interpolation qualifiers,
wave/subgroup operations, barriers and memory models. No silent semantic
rewrites are permitted: differences become diagnostics or explicit opt-in policy.

## Proposed syntax

```xsl
shader Forward {
    stage vertex;
    stage fragment;

    struct VertexIn {
        float3 position : POSITION;
        float2 uv       : TEXCOORD0;
    };

    struct VertexOut {
        float4 position : SV_Position;
        float2 uv       : TEXCOORD0;
    };

    @group(0) @binding(0)
    uniform Camera { float4x4 viewProjection; };

    @group(1) @binding(0)
    texture2D albedo;

    @group(1) @binding(1)
    sampler linearSampler;

    VertexOut VSMain(VertexIn v) {
        VertexOut o;
        o.position = mul(viewProjection, float4(v.position, 1.0));
        o.uv = v.uv;
        return o;
    }

    float4 PSMain(VertexOut i) : SV_Target0 {
        return sample(albedo, linearSampler, i.uv);
    }
}
```

The sample is illustrative syntax for the language specification, not a claim
that the current compiler accepts it.

## Backend names in API

`D3D11_HLSL`, `D3D12_DXIL`, `VULKAN_GLSL`, `VULKAN_SPIRV`,
`OPENGL_GLSL`, `OPENGLES_GLSLES`, `WEBGPU_WGSL`, `APPLE_MSL`,
`SONY_GNM`, `XBOX_DXIL`, `XSL_IR`.

Each target request carries backend version/profile, stage, entry point,
optimization/debug flags, defines, include roots, capability set and output
kind (source/binary). Reflection output is standardized and includes resource
bindings, IO, constant layout, workgroup size and required capabilities.

## Compiler implementation milestones

1. Lexer, source spans, token diagnostics and include handling.
2. Recursive-descent parser and AST for declarations, expressions, functions,
   structs, attributes, resource types and control flow.
3. Name resolution, type checking, overload resolution and stage validation.
4. Typed XSL IR and reflection/layout engine.
5. HLSL emitter plus DXC invocation; golden tests against DXIL validation.
6. GLSL 450 and SPIR-V paths with glslang/shaderc/DXC integration.
7. WGSL emitter and validation; MSL emitter behind Apple SDK builds.
8. GLSL ES profiles and capability-driven legalization.
9. Proprietary console adapters only when licensed SDK/compiler is installed.
10. Cross-target conformance suite: equivalent shader fixtures, reflection
    comparisons, numerical tests and backend-specific negative diagnostics.

## Pre-production target policy\n\nPlayStation 5 / GNM is a declared future target only. The pre-production compiler\nmay expose the target enum, capability profile, adapter interface, build option,\nplaceholder diagnostics and documentation, but must not ship a fake GNM emitter,\nclaim PS5 compatibility, or generate console-ready artifacts without Sony's\nauthorized SDK/compiler and validation. The adapter is intentionally unimplemented\nand disabled by default. This is a roadmap marker, not a supported backend.\n\n## Honest implementation status

The existing repository compiler implementation is a small HLSL directive bridge,
not this full frontend. This document defines the multi-target architecture.
No GNM/PS compiler is included: GNM is proprietary and requires Sony's authorized
SDK/toolchain. Metal compilation requires Apple's toolchain. Emitting a text
dialect alone does not establish that it compiles or is semantically equivalent.

## Implemented code milestone (partial)

The current C++ dispatch has a D3D12/Xbox HLSL source bridge, XSLIR passthrough,
and initial source rewriting for GLSL/OpenGL ES and MSL. It strips a small set
of stage/entry metadata and maps a few vector spellings. This is not yet a
complete or production-safe transpiler: there is no lexer/parser/typed AST,
resource/binding reflection, full IO/stage lowering, WGSL emitter, robust MSL
emitter, or native compiler invocation. The current portable subset should be
considered experimental and must be validated with target compilers before use.

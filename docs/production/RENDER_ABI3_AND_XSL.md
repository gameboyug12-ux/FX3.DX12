# Render ABI v3 and XSL shader language — implementation status

This change introduces the ABI contract in `include/XWe/RenderingABI3.h`
and a strict shader-transpiler API in `include/XWe/ShaderTranspiler.hpp`.

## ABI model

ABI v3 is separate from ABI v2 (no v2 table layout mutation). It describes
device/resource/shader/pipeline/swapchain lifetimes, acquire, command recording,
resource barriers, render passes, pipeline and buffer binding, draw/draw-indexed,
compute dispatch, submit/fence/present, resize and idle. Handles are opaque
64-bit values and all public structs carry `struct_size`.

**Important:** this is a contract, not a completed native provider. The
D3D12 implementation must validate every handle/descriptor, own COM objects,
track resource states, serialize queue/fence lifetimes, implement swapchain
resize safely, and return DEVICE_LOST/backend errors. ABI v3 is not production
ready until a provider and conformance tests implement every required entry.

## XSL (XWe Shader Language) subset v1

The intended portable syntax is HLSL-inspired: typed values, stage declarations,
semantic IO, resource bindings, constant buffers and common math intrinsics.
Compilation pipeline is intended to be:

`XSL source -> lexer/parser -> typed AST -> backend lowering -> native shader compiler`

Native outputs/compiler paths:
- D3D12: HLSL -> DXC -> DXIL.
- Vulkan: GLSL or HLSL -> shaderc/DXC -> SPIR-V.
- Metal: MSL -> Metal compiler (macOS).
- WebGPU: WGSL -> WebGPU implementation compiler.

The current C++ front end is intentionally minimal: D3D12 accepts validated
HLSL source as a source bridge; Vulkan/Metal/WebGPU fail explicitly rather than
claiming a transpilation that does not exist. AST, semantic type checking,
portable resource binding remapping and backend code generators are future
implementation work.

## Pre-production exit criteria

- Native D3D12 ABI provider passes ABI conformance, debug-layer and WARP tests.
- Resource state tracking and lifetime validation, resize/device-loss recovery.
- DXC integration, shader cache keyed by source/options/compiler version.
- XSL parser/AST and at least equivalent vertex/pixel/compute lowering for each
  advertised backend, with golden shader tests.
- Vulkan/Metal/WebGPU providers separately feature-gated and validated.
- CI builds Debug/Release and runs unit, integration and GPU smoke tests.

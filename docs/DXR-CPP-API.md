# Native C++ DirectX Raytracing (DXR) API

`DX12RaytracingRenderer` is a high-level convenience facade over the existing D3D12 ray-tracing modules. It performs real hardware DXR work (BLAS/TLAS builds, state-object pipeline, shader binding table and `DispatchRays`), not a rasterized imitation. It requires Windows, a D3D12 device exposing DXR Tier 1.0 or later, a compatible driver and DXC.

## Build

The source is registered in the `xwe_dx` shared engine target. Configure with DXC available:

```powershell
cmake -S . -B build -A x64 -DXWE_BUILD_DX12_BACKEND=ON -DDXC_EXECUTABLE="C:/path/to/dxc.exe"
cmake --build build --config Release
```

## API flow

```cpp
#include "XWe/DX/DX12/DX12RaytracingRenderer.hpp"
using namespace XWe::DX::DX12;

DX12RaytracingRenderer rt;
HRESULT hr = rt.Initialize(device);                 // queries D3D12_OPTIONS5 / ID3D12Device5
if (FAILED(hr)) return hr;                           // unsupported GPU -> graceful failure
hr = rt.CreatePipeline(L"engine/shaders/pathtrace.dxil");
if (FAILED(hr)) return hr;                            // RayGen, Miss, TriangleHitGroup SBT

// VB: tightly packed or interleaved vertices with float3 POSITION at byte offset 0.
// IB: optional R16_UINT or R32_UINT triangle indices.
hr = rt.BuildTriangleBLAS(cmdList4, vertexBuffer, vertexCount, vertexStride,
                          indexBuffer, indexCount, DXGI_FORMAT_R32_UINT);
if (FAILED(hr)) return hr;

DX12RTInstance instance; // identity transform; set its 3x4 transform for placement
instance.instance_id = 0;
hr = rt.BuildTLAS(cmdList4, {instance});
if (FAILED(hr)) return hr;

// Create TLAS SRV at CPU descriptor t0; fill the contiguous t0..t4 SRV table
// and u0 output UAV in a shader-visible CBV/SRV/UAV heap.
rt.CreateTLAS_SRV(device, cpuTlasSrv);
// Transition output texture to UNORDERED_ACCESS before dispatch.
hr = rt.Dispatch(cmdList4, shaderVisibleHeap, srvTableT0, uavTableU0,
                 outputWidth, outputHeight, 1);
// After DispatchRays, transition output texture to the state consumed by the
// compositor/copy/present path and submit/fence the command list.
```

## Contracts and scope

- The supplied DXIL library must export `RayGen`, `Miss` and `ClosestHit`; the pipeline creates `TriangleHitGroup`.
- The SRV table begins at `t0` and must contain the count passed to `CreatePipeline` (default five for `pathtrace.hlsl`). The first descriptor is the TLAS SRV. The output UAV table starts at `u0`.
- BLAS input is one triangle geometry: vertex positions are `R32G32B32_FLOAT` at byte offset zero; optional index buffer is R16_UINT or R32_UINT. The caller owns vertex/index resources and must keep them alive through GPU execution.
- The class currently retains one BLAS and builds TLAS instances of that same BLAS. Multi-mesh BLAS arrays, per-instance hit records/material tables, resource transitions, command submission/fences, output allocation and presentation remain the host renderer's responsibility.
- `pathtrace.hlsl` is a simple single-bounce visibility/closest-hit preview shader. The repository's `hybrid_deferred.hlsl` is a more advanced hybrid shader but expects its complete 16-SRV G-buffer/material/frame-data layout; this facade does not synthesize those resources.
- This is a native DXR API implementation, not a claim that the Python Qt viewport is now DXR-powered. Runtime build/device validation is still needed on a Windows DXR-capable machine.

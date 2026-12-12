# DX12 / DXR / DirectStorage integration status for 0.5.6_s

## Added to this branch
- `XWe::Input::Input`: platform-neutral key/button edge tracking, mouse state, gameplay action mapping, optional Win32 message ingestion.
- `XWe::Mesh::MeshData`: CPU-side mesh vertices, indices, submeshes, bounds and validation.
- `XWe::DX::DX12::DX12Renderer`: initial HWND swap-chain, D3D12 device/queue, RTV/DSV/depth, frame recording, present/resize and indexed draw API.
- `XWe::DX::DX12::DX12Mesh`: GPU vertex/index buffers upload API.
- `XWe::Storage::DirectStorage`: DirectStorage factory/queue initialization attempt and explicit non-DStorage fallback signal.
- Existing DXR foundation remains in `DX12RaytracingApi`, `DX12AccelerationStructure`, `DX12ShaderBindingTable` and `DX12RaytracingDispatch`.
- CMake source and library link entries were updated.

## Not yet a complete production renderer
This is an initial integration layer, not a finished rendering system:
- DX12Mesh upload staging resource lifetime needs a fence-retirement owner; current upload helper does not retain staging resources and must be corrected before relying on async GPU uploads.
- The renderer currently clears and draws only; no built-in default root signature, shader PSO, material system, descriptor allocator, texture pipeline, render graph, MSAA or multi-queue scheduler.
- DXR is not yet connected to the new swap-chain renderer; scene BLAS/TLAS lifetime, DXR dispatch, SBT population and output composition still need integration.
- DirectStorage::Enqueue and Wait deliberately return E_NOTIMPL until a real IDStorageFile ownership/open API and IDStorageStatusArray completion plumbing are added. Queue creation only is not full asset streaming.
- Win32 input message processing is an event-feed API; caller must forward window messages and call Update/EndFrame.
- No Windows/MSVC/DXC build or GPU runtime test was run in this environment.

## Required next work
1. Add upload staging-retirement fences and test DX12Mesh.
2. Add device capability probing for DXR tier and DirectStorage support.
3. Finish file handle/open API, status arrays, cancellation and decompression request path.
4. Integrate the DXR pipeline + BLAS/TLAS + SBT + DispatchRays into DX12Renderer.
5. Build on Windows with Windows SDK, DXC, DirectStorage SDK/runtime and DXR-capable GPU; run debug-layer validation.


## Hybrid Deferred DXR pipeline hookup

The renderer API now exposes an explicit hybrid-deferred route:
- `InitializeRaytracing()` queries DXR support and obtains a command-list4 interface.
- `CreateHybridDeferredRaytracingPipeline(path)` creates the state object with the 12-SRV layout expected by `shaders/hybrid_deferred.hlsl`.
- `CreateRaytracingShaderBindingTable()` creates the 3-record SBT (RayGen, Miss, TriangleHitGroup).
- `DispatchRaytracing(heap, srvTable, uavTable, width, height)` binds the descriptor tables and calls `DispatchRays`.
- CMake now emits `engine/shaders/hybrid_deferred.dxil` using DXC `lib_6_3`.

The caller still owns and must populate the shader-visible descriptor heap in the exact shader register order (t0..t11 and u0), provide valid G-buffer and structured-buffer resources, and transition the output UAV into/out of UAV state. The API does not create the raster G-buffer pass, its render targets, material/geometry buffers, or scene TLAS instances. Those are the next integration layer; this commit is a pipeline/SBT/dispatch hookup, not a complete deferred renderer. Dispatch must be recorded inside an open command-list frame before submission.


## Single structured pixel G-buffer

Added `DX12DeferredGBuffer`: one structured-buffer record per pixel (48-byte CPU/HLSL layout) containing albedo, material index, octahedral normal, roughness, metallic, emissive and AO. It exposes UAV/SRV descriptors and explicit resource transitions; depth remains a separate depth texture/SRV. The hybrid deferred shader reads one `StructuredBuffer<GBufferPixel>` record indexed by dispatch pixel and defines separate texture-array slots (base color, normal, ORM, emissive).

Texture-array descriptor bindings are currently a layout contract; texture-layer metadata/sampling and the raster material pass that populates the structured UAV are not implemented yet. The legacy multi-RT `DX12GBuffer` remains available.

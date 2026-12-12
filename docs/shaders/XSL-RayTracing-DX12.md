# XSL Ray Tracing API — DX12

Header: `XWe/XSLRayTracing.hpp`. Implementation: `src/rendering/XSLRayTracing.cpp`.
The API is platform-neutral descriptor/validation vocabulary; its DX12 mapping is
DXR 1.1 concepts and DXC library profile `lib_6_6`.

It models:
- BLAS geometry: triangle buffers or procedural AABBs, build/update flags.
- TLAS instance capacity.
- Ray-generation, miss, closest-hit, any-hit, intersection and callable exports.
- Triangle/procedural hit groups and local/global register bindings.
- Payload/attribute sizes and recursion depth.
- DispatchRays dimensions and selected ray-generation export.

Validation catches descriptor-level mistakes before a D3D12 device is needed.
This commit does **not** create ID3D12Device5/ID3D12GraphicsCommandList4 resources,
build native acceleration structures, allocate descriptor heaps/SBT records, or
execute DispatchRays. Those are the next native Windows DXR adapter layer.
The XSL source grammar/codegen for ray-tracing constructs is also not yet
implemented; this is the typed API contract and validation groundwork.

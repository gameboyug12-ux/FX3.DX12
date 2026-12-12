#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace XWe::XSL::RayTracing {
// Backend-neutral vocabulary. DX12 lowering maps these to DXR 1.1 concepts:
// BLAS/TLAS, D3D12_RAYTRACING_PIPELINE_STATE_DESC, and shader tables.
enum class GeometryKind : uint8_t { Triangles, Aabbs };
enum class BuildMode : uint8_t { Build, Update };
enum class ResourceAccess : uint8_t { Read, Write, ReadWrite };
enum class ShaderKind : uint8_t { RayGeneration, Miss, ClosestHit, AnyHit, Intersection, Callable };
struct GeometryDesc {
 GeometryKind kind=GeometryKind::Triangles;
 uint32_t vertexStride=12, vertexCount=0, indexCount=0;
 uint32_t aabbStride=24, aabbCount=0;
 bool opaque=true, allowDuplicateAnyHit=false;
};
struct AccelerationStructureDesc {
 bool topLevel=false, allowUpdate=false, preferFastTrace=true, preferFastBuild=false;
 uint32_t maxInstances=0;
 std::vector<GeometryDesc> geometries;
};
struct ShaderExport { ShaderKind kind; std::string name; std::string hitGroup; };
struct HitGroupDesc {
 std::string name, closestHit, anyHit, intersection;
 bool procedural=false;
};
struct RootBinding { uint32_t registerIndex=0, registerSpace=0, descriptorCount=1; ResourceAccess access=ResourceAccess::Read; };
struct PipelineDesc {
 uint32_t maxPayloadBytes=32, maxAttributeBytes=8, maxRecursionDepth=1;
 std::vector<ShaderExport> exports;
 std::vector<HitGroupDesc> hitGroups;
 std::vector<RootBinding> globalBindings, localBindings;
};
struct DispatchRaysDesc { uint32_t width=1,height=1,depth=1; std::string rayGeneration; };
struct Validation { bool valid=false; std::vector<std::string> errors; };
// Checks DXR-relevant limits and symbol consistency without requiring a device.
Validation validate(const AccelerationStructureDesc&);
Validation validate(const PipelineDesc&);
Validation validate(const DispatchRaysDesc&, const PipelineDesc&);
// HLSL/DXR shader model target is lib_6_3 (DXR 1.0) or lib_6_6 (DXR 1.1).
const char* dxcProfile(const PipelineDesc&) noexcept;
}

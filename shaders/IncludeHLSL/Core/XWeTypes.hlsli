#ifndef XWE_TYPES_HLSLI
#define XWE_TYPES_HLSLI
// XWe shader aliases; not a CPU/GPU ABI guarantee.
typedef float XWeFloat;
typedef float2 XWeFloat2;
typedef float3 XWeFloat3;
typedef float4 XWeFloat4;
typedef int XWeInt;
typedef uint XWeUInt;
typedef float2x2 XWeMat2;
typedef float3x3 XWeMat3;
typedef float4x4 XWeMat4;
struct XWeVertex { XWeFloat3 Position; XWeFloat3 Normal; XWeFloat2 UV0; XWeFloat4 Color; };
struct XWeMaterialSurface { XWeFloat3 Albedo; XWeFloat Metallic; XWeFloat Roughness; XWeFloat3 Emissive; };
#endif

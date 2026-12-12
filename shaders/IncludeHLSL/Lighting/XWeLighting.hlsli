#ifndef XWE_LIGHTING_HLSLI
#define XWE_LIGHTING_HLSLI
#include "../Core/XWeTypes.hlsli"
#include "../Math/XWeMath.hlsli"
struct XWeDirectionalLight { float3 DirectionWS; float3 Radiance; };
float3 XWeLambertDiffuse(XWeMaterialSurface m,float3 normalWS,XWeDirectionalLight l) {
 float nDotL=saturate(dot(XWeSafeNormalize(normalWS),XWeSafeNormalize(l.DirectionWS)));
 return m.Albedo*l.Radiance*(nDotL/XWE_PI);
}
#endif

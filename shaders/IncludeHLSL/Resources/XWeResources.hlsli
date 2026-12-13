#ifndef XWE_RESOURCES_HLSLI
#define XWE_RESOURCES_HLSLI
Texture2D<float4> XWeAlbedoTexture : register(t0, XWE_TEXTURE_SPACE);
Texture2D<float4> XWeNormalTexture : register(t1, XWE_TEXTURE_SPACE);
Texture2D<float4> XWeORMTexture : register(t2, XWE_TEXTURE_SPACE);
SamplerState XWeLinearWrap : register(s0, XWE_TEXTURE_SPACE);
SamplerState XWeLinearClamp : register(s1, XWE_TEXTURE_SPACE);
#endif

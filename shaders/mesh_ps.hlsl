#include "IncludeHLSL/Core/XWeTypes.hlsli"
#include "IncludeHLSL/Math/XWeMath.hlsli"
struct PSInput { XWeFloat4 Position : SV_Position; XWeFloat3 Normal : NORMAL; XWeFloat4 Color : COLOR; };
float4 PSMain(PSInput input) : SV_Target0 {
    const XWeFloat3 normal = XWeSafeNormalize(input.Normal);
    const XWeFloat3 lightDirection = XWeSafeNormalize(XWeFloat3(-0.45f, 0.8f, -0.35f));
    const float diffuse = saturate(dot(normal, lightDirection));
    const float lighting = 0.18f + diffuse * 0.82f;
    return float4(input.Color.rgb * lighting, input.Color.a);
}

// FX3 textured mesh shader; shared XWe math/types, preserve legacy t0/s0 ABI.
#include "IncludeHLSL/Core/XWeTypes.hlsli"
#include "IncludeHLSL/Math/XWeMath.hlsli"
Texture2D<float4> Albedo : register(t0);
SamplerState LinearWrap : register(s0);

struct VSInput { XWeFloat3 position : POSITION; XWeFloat2 uv : TEXCOORD0; XWeFloat3 normal : NORMAL; };
struct PSInput { XWeFloat4 position : SV_POSITION; XWeFloat2 uv : TEXCOORD0; XWeFloat3 normal : NORMAL; };

PSInput VSMain(VSInput input) {
    PSInput output;
    output.position = XWeFloat4(input.position, 1.0);
    output.uv = input.uv;
    output.normal = XWeSafeNormalize(input.normal);
    return output;
}
float4 PSMain(PSInput input) : SV_TARGET {
    XWeFloat3 n = XWeSafeNormalize(input.normal);
    XWeFloat3 lightDir = XWeSafeNormalize(XWeFloat3(-0.4, 0.8, -0.5));
    float light = 0.25 + 0.75 * saturate(dot(n, lightDir));
    return float4(Albedo.Sample(LinearWrap, input.uv).rgb * light, 1.0);
}

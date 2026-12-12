Texture2D<float4> SourceColor : register(t0);
SamplerState LinearClamp : register(s0);

struct PSInput {
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

float FxaaLuma(float3 color)
{
    // Perceptual luma used by FXAA edge detection.
    return dot(color, float3(0.299, 0.587, 0.114));
}

// FXAA-style spatial edge filter fused into the existing spatial upscale pass.
// The source texture is the low-resolution scene color; the fullscreen pass
// writes directly at the swap-chain resolution.
float4 PSMain(PSInput input) : SV_Target0
{
    uint sourceWidth, sourceHeight;
    SourceColor.GetDimensions(sourceWidth, sourceHeight);
    float2 texel = 1.0 / float2(max(sourceWidth, 1u), max(sourceHeight, 1u));
    float2 uv = input.uv;

    float3 rgbM  = SourceColor.SampleLevel(LinearClamp, uv, 0).rgb;
    float3 rgbN  = SourceColor.SampleLevel(LinearClamp, uv + float2(0, -texel.y), 0).rgb;
    float3 rgbS  = SourceColor.SampleLevel(LinearClamp, uv + float2(0,  texel.y), 0).rgb;
    float3 rgbW  = SourceColor.SampleLevel(LinearClamp, uv + float2(-texel.x, 0), 0).rgb;
    float3 rgbE  = SourceColor.SampleLevel(LinearClamp, uv + float2( texel.x, 0), 0).rgb;
    float3 rgbNW = SourceColor.SampleLevel(LinearClamp, uv + float2(-texel.x, -texel.y), 0).rgb;
    float3 rgbNE = SourceColor.SampleLevel(LinearClamp, uv + float2( texel.x, -texel.y), 0).rgb;
    float3 rgbSW = SourceColor.SampleLevel(LinearClamp, uv + float2(-texel.x,  texel.y), 0).rgb;
    float3 rgbSE = SourceColor.SampleLevel(LinearClamp, uv + float2( texel.x,  texel.y), 0).rgb;

    float lumaM  = FxaaLuma(rgbM);
    float lumaN  = FxaaLuma(rgbN);
    float lumaS  = FxaaLuma(rgbS);
    float lumaW  = FxaaLuma(rgbW);
    float lumaE  = FxaaLuma(rgbE);
    float lumaNW = FxaaLuma(rgbNW);
    float lumaNE = FxaaLuma(rgbNE);
    float lumaSW = FxaaLuma(rgbSW);
    float lumaSE = FxaaLuma(rgbSE);

    float lumaMin = min(lumaM, min(min(lumaN, lumaS), min(lumaW, lumaE)));
    float lumaMax = max(lumaM, max(max(lumaN, lumaS), max(lumaW, lumaE)));
    float lumaRange = lumaMax - lumaMin;

    // Quality preset thresholds. Skip low-contrast regions to preserve detail.
    if (lumaRange < max(0.0312, lumaMax * 0.125))
        return float4(rgbM, 1.0);

    float edgeH =
        abs(-2.0 * lumaM + lumaN + lumaS) * 2.0 +
        abs(-2.0 * lumaW + lumaNW + lumaSW) +
        abs(-2.0 * lumaE + lumaNE + lumaSE);
    float edgeV =
        abs(-2.0 * lumaM + lumaW + lumaE) * 2.0 +
        abs(-2.0 * lumaN + lumaNW + lumaNE) +
        abs(-2.0 * lumaS + lumaSW + lumaSE);

    bool horizontal = edgeH >= edgeV;
    float luma1 = horizontal ? lumaN : lumaW;
    float luma2 = horizontal ? lumaS : lumaE;
    float gradient1 = abs(luma1 - lumaM);
    float gradient2 = abs(luma2 - lumaM);
    bool useFirst = gradient1 >= gradient2;
    float strongestGradient = max(gradient1, gradient2);
    float edgeLuma = useFirst ? luma1 : luma2;
    float gradientThreshold = strongestGradient * 0.25;

    // Search along the edge tangent; blend perpendicular to the edge.
    float2 normalStep = horizontal ? float2(texel.x, 0.0) : float2(0.0, texel.y);
    float2 edgeUV = uv + (horizontal
        ? float2(0.0, (useFirst ? -1.0 : 1.0) * texel.y)
        : float2((useFirst ? -1.0 : 1.0) * texel.x, 0.0));
    float lumaAverage = 0.5 * (lumaM + edgeLuma);

    float2 uvA = edgeUV - normalStep;
    float2 uvB = edgeUV + normalStep;
    float lumaA = FxaaLuma(SourceColor.SampleLevel(LinearClamp, uvA, 0).rgb);
    float lumaB = FxaaLuma(SourceColor.SampleLevel(LinearClamp, uvB, 0).rgb);
    bool doneA = abs(lumaA - lumaAverage) >= gradientThreshold;
    bool doneB = abs(lumaB - lumaAverage) >= gradientThreshold;

    // Bounded endpoint search (quality preset: up to 8 source texels).
    [unroll]
    for (int i = 0; i < 8; ++i)
    {
        if (doneA && doneB) break;
        if (!doneA)
        {
            uvA -= normalStep;
            lumaA = FxaaLuma(SourceColor.SampleLevel(LinearClamp, uvA, 0).rgb);
            doneA = abs(lumaA - lumaAverage) >= gradientThreshold;
        }
        if (!doneB)
        {
            uvB += normalStep;
            lumaB = FxaaLuma(SourceColor.SampleLevel(LinearClamp, uvB, 0).rgb);
            doneB = abs(lumaB - lumaAverage) >= gradientThreshold;
        }
    }

    float distanceA = horizontal ? abs(uv.x - uvA.x) : abs(uv.y - uvA.y);
    float distanceB = horizontal ? abs(uvB.x - uv.x) : abs(uvB.y - uv.y);
    float nearestDistance = min(distanceA, distanceB);
    float span = max(distanceA + distanceB, 1e-5);
    float edgeBlend = saturate(0.5 - nearestDistance / span);

    float endpointLuma = distanceA < distanceB ? lumaA : lumaB;
    if ((lumaM - lumaAverage) * (endpointLuma - lumaAverage) >= 0.0)
        edgeBlend = 0.0;

    float neighborhood = (
        2.0 * (lumaN + lumaS + lumaW + lumaE) +
        lumaNW + lumaNE + lumaSW + lumaSE) / 12.0;
    float subpixel = saturate(abs(neighborhood - lumaM) / max(lumaRange, 1e-5));
    subpixel = subpixel * subpixel * (3.0 - 2.0 * subpixel);
    subpixel = subpixel * subpixel * 0.75; // quality preset subpixel strength

    float finalBlend = max(edgeBlend, subpixel);
    float2 finalUV = uv;
    if (horizontal)
        finalUV.y += (useFirst ? -1.0 : 1.0) * finalBlend * texel.y;
    else
        finalUV.x += (useFirst ? -1.0 : 1.0) * finalBlend * texel.x;

    return float4(SourceColor.SampleLevel(LinearClamp, finalUV, 0).rgb, 1.0);
}

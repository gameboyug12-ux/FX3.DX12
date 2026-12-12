#include "IncludeHLSL/Core/XWeTypes.hlsli"
#include "IncludeHLSL/Math/XWeMath.hlsli"
cbuffer FrameConstants : register(b0) {
    row_major XWeMat4 World;
    row_major XWeMat4 ViewProjection;
};
struct VSInput { XWeFloat3 Position : POSITION; XWeFloat3 Normal : NORMAL; XWeFloat4 Color : COLOR; };
struct VSOutput { XWeFloat4 Position : SV_Position; XWeFloat3 Normal : NORMAL; XWeFloat4 Color : COLOR; };
VSOutput VSMain(VSInput input) {
    VSOutput output;
    XWeFloat4 worldPosition = mul(XWeFloat4(input.Position, 1.0f), World);
    output.Position = mul(worldPosition, ViewProjection);
    // Preserve current frame-CBV layout. For non-uniform scale, use a dedicated
    // inverse-transpose normal matrix in a future ABI revision.
    output.Normal = XWeSafeNormalize(mul(XWeFloat4(input.Normal, 0.0f), World).xyz);
    output.Color = input.Color;
    return output;
}

#include "IncludeHLSL/Core/XWeTypes.hlsli"
struct VSOutput { XWeFloat4 position : SV_Position; XWeFloat2 uv : TEXCOORD0; };
VSOutput VSMain(uint vertex_id : SV_VertexID) {
    VSOutput output;
    if (vertex_id == 0) { output.position=float4(-1.0,-1.0,0.0,1.0); output.uv=float2(0.0,1.0); }
    else if (vertex_id == 1) { output.position=float4(-1.0,3.0,0.0,1.0); output.uv=float2(0.0,-1.0); }
    else { output.position=float4(3.0,-1.0,0.0,1.0); output.uv=float2(2.0,1.0); }
    return output;
}

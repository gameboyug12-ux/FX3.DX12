// XSL v0.1: directive-bearing HLSL bridge; DXC remains the native compiler.
@stage(vertex)
@entry(VSMain)
struct VSOut { float4 position : SV_Position; };
VSOut VSMain(uint vertexId : SV_VertexID) {
    VSOut o;
    float2 p[3] = { float2(0.0,0.5), float2(0.5,-0.5), float2(-0.5,-0.5) };
    o.position = float4(p[vertexId],0.0,1.0);
    return o;
}

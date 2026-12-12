#include "../IncludeHLSL/Core/XWeTypes.hlsli"
Texture2D<float> SourceDepth : register(t0);
RWTexture2D<float> DestinationDepth : register(u0);
cbuffer HZBReduceConstants : register(b0) { uint2 SourceSize; XWeUInt ReverseZ; XWeUInt Reserved; };
[numthreads(8,8,1)]
void CSMain(uint3 id : SV_DispatchThreadID) {
    uint dw,dh; DestinationDepth.GetDimensions(dw,dh);
    if(id.x>=dw||id.y>=dh)return;
    uint2 p=id.xy*2;
    uint2 maxCoord=SourceSize-1;
    uint2 p0=min(p,maxCoord), p1=min(p+uint2(1,0),maxCoord);
    uint2 p2=min(p+uint2(0,1),maxCoord), p3=min(p+uint2(1,1),maxCoord);
    float d0=SourceDepth.Load(int3(p0,0)),d1=SourceDepth.Load(int3(p1,0));
    float d2=SourceDepth.Load(int3(p2,0)),d3=SourceDepth.Load(int3(p3,0));
    DestinationDepth[id.xy]=ReverseZ!=0?min(min(d0,d1),min(d2,d3)):max(max(d0,d1),max(d2,d3));
}

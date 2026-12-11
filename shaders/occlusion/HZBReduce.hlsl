// Conservative HZB depth reduction for D3D12.
// Dispatch once per destination mip; source/destination mip SRV/UAVs are bound by
// the renderer. For standard Z, max depth is conservative; for reverse-Z, min.
Texture2D<float> SourceDepth : register(t0);
RWTexture2D<float> DestinationDepth : register(u0);
cbuffer HZBReduceConstants : register(b0) {
    uint2 DestinationSize;
    uint SourceMip;
    uint ReverseZ;
};
[numthreads(8,8,1)]
void CSMain(uint3 id : SV_DispatchThreadID) {
    if (id.x >= DestinationSize.x || id.y >= DestinationSize.y) return;
    uint2 src = id.xy * 2;
    float d0=SourceDepth.Load(int3(src,0));
    float d1=SourceDepth.Load(int3(src+uint2(1,0),0));
    float d2=SourceDepth.Load(int3(src+uint2(0,1),0));
    float d3=SourceDepth.Load(int3(src+uint2(1,1),0));
    float reduced = ReverseZ != 0 ? min(min(d0,d1),min(d2,d3))
                                  : max(max(d0,d1),max(d2,d3));
    DestinationDepth[id.xy]=reduced;
}

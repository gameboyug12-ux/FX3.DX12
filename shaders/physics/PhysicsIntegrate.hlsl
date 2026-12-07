// First GPU simulation kernel for FX3's custom compute physics.
// One thread owns one body state. Collision/contact solving is added in later passes.
struct BodyState
{
    float3 position;
    float inverseMass;
    float3 linearVelocity;
    float pad0;
};

StructuredBuffer<float> BodyInverseMass : register(t1); // Reserved for split-property layout.
RWStructuredBuffer<BodyState> Bodies : register(u0);

cbuffer IntegrateConstants : register(b0)
{
    float DeltaSeconds;
    float3 Gravity;
    uint BodyCount;
    uint3 Padding;
};

[numthreads(256, 1, 1)]
void CSMain(uint3 dispatchThreadId : SV_DispatchThreadID)
{
    const uint index = dispatchThreadId.x;
    if (index >= BodyCount)
        return;

    BodyState body = Bodies[index];
    if (body.inverseMass <= 0.0f)
        return; // Static/kinematic bodies are not integrated by this kernel.

    body.linearVelocity += Gravity * DeltaSeconds;
    body.position += body.linearVelocity * DeltaSeconds;
    Bodies[index] = body;
}

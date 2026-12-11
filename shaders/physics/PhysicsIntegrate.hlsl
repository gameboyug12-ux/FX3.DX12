// Prototype GPU rigid-body kernel: gravity + sphere/bounding-sphere contacts.
// Shape-specific box/capsule/plane manifolds and scalable broadphase are subsequent passes.
struct BodyState
{
    float3 position;
    float inverseMass;
    float3 linearVelocity;
    float radius;
    float restitution;
    float friction;
    float2 padding;
};

StructuredBuffer<BodyState> InputBodies : register(t0);
RWStructuredBuffer<BodyState> OutputBodies : register(u0);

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
    const uint i = dispatchThreadId.x;
    if (i >= BodyCount)
        return;

    BodyState body = InputBodies[i];
    if (body.inverseMass <= 0.0f || body.radius <= 0.0f)
    {
        OutputBodies[i] = body;
        return;
    }

    body.linearVelocity += Gravity * DeltaSeconds;
    float3 predicted = body.position + body.linearVelocity * DeltaSeconds;
    float3 correction = 0.0f;
    float3 velocityDelta = 0.0f;

    // O(N^2) starter broadphase: intended for small prototype scenes.
    // Each thread writes only its own output slot, so no inter-thread atomics are needed.
    [loop]
    for (uint j = 0; j < BodyCount; ++j)
    {
        if (j == i) continue;
        BodyState other = InputBodies[j];
        if (other.radius == 0.0f) continue;
        if (body.inverseMass + other.inverseMass <= 0.0f) continue;

        if (other.radius < 0.0f) // axis-aligned static plane; normal is +Y
        {
            const float penetration = body.radius - (predicted.y - other.position.y);
            if (penetration <= 0.0f) continue;
            correction.y += penetration * 0.8f;
            float3 relative = body.linearVelocity - other.linearVelocity;
            if (relative.y < 0.0f)
            {
                const float impulseN = -(1.0f + min(body.restitution, other.restitution)) * relative.y / body.inverseMass;
                velocityDelta.y += impulseN * body.inverseMass;
                float2 tangentVelocity = relative.xz;
                float tangentLength = length(tangentVelocity);
                if (tangentLength > 1.0e-5f)
                {
                    float2 tangent = tangentVelocity / tangentLength;
                    float frictionImpulse = min(tangentLength / body.inverseMass,
                        impulseN * sqrt(max(0.0f, body.friction * other.friction)));
                    velocityDelta.xz -= tangent * frictionImpulse * body.inverseMass;
                }
            }
            continue;
        }

        float3 otherVelocity = other.linearVelocity;
        if (other.inverseMass > 0.0f)
            otherVelocity += Gravity * DeltaSeconds;
        float3 otherPredicted = other.position + otherVelocity * DeltaSeconds;
        float3 separation = predicted - otherPredicted;
        float distanceSquared = dot(separation, separation);
        float combinedRadius = body.radius + other.radius;
        if (distanceSquared >= combinedRadius * combinedRadius) continue;

        float distance = sqrt(max(distanceSquared, 1.0e-10f));
        float3 normal = distance > 1.0e-5f ? separation / distance : float3(0.0f, 1.0f, 0.0f);
        float invMassSum = body.inverseMass + other.inverseMass;
        float penetration = combinedRadius - distance;
        correction += normal * (penetration * 0.8f * body.inverseMass / invMassSum);

        float3 relativeVelocity = body.linearVelocity - otherVelocity;
        float normalSpeed = dot(relativeVelocity, normal);
        if (normalSpeed < 0.0f)
        {
            float restitution = min(body.restitution, other.restitution);
            float impulseMagnitude = -(1.0f + restitution) * normalSpeed / invMassSum;
            float3 impulse = normal * impulseMagnitude;
            velocityDelta += impulse * body.inverseMass;

            float3 tangentVelocity = relativeVelocity - normal * normalSpeed;
            float tangentLength = length(tangentVelocity);
            if (tangentLength > 1.0e-5f)
            {
                float3 tangent = tangentVelocity / tangentLength;
                float frictionImpulse = min(tangentLength / invMassSum,
                    impulseMagnitude * sqrt(max(0.0f, body.friction * other.friction)));
                velocityDelta -= tangent * frictionImpulse * body.inverseMass;
            }
        }
    }

    body.position = predicted + correction;
    body.linearVelocity += velocityDelta;
    OutputBodies[i] = body;
}

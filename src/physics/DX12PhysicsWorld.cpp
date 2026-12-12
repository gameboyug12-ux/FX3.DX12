#include "XWe/Physics/DX12PhysicsWorld.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace XWe::Physics {
namespace {
Gameplay::Vec3 Sub(Gameplay::Vec3 a, Gameplay::Vec3 b) noexcept {
    return {a.x-b.x, a.y-b.y, a.z-b.z};
}
float Dot(Gameplay::Vec3 a, Gameplay::Vec3 b) noexcept {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}
Gameplay::Vec3 Normalize(Gameplay::Vec3 v) noexcept {
    const float length = std::sqrt(Dot(v,v));
    return length > 1.0e-6f ? Gameplay::Vec3{v.x/length,v.y/length,v.z/length} : Gameplay::Vec3{};
}
float BoundingRadius(const PhysicsObjectDesc& desc) noexcept {
    const auto d = desc.dimensions;
    switch (desc.shape) {
    case PhysicsShapeType::Sphere: return d.x;
    case PhysicsShapeType::Capsule: return d.x + d.y;
    case PhysicsShapeType::Box: return std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
    case PhysicsShapeType::Plane: return -1.0f;
    }
    return 0.0f;
}
std::uint64_t PackID(PhysicsObjectID id) noexcept {
    return (static_cast<std::uint64_t>(id.generation) << 32u) | id.index;
}
}

HRESULT DX12PhysicsWorld::Initialize(ID3D12Device* device,
    const std::filesystem::path& shader) noexcept {
    last_step_result_ = backend_.Initialize(device, shader);
    return last_step_result_;
}

void DX12PhysicsWorld::Shutdown() noexcept {
    backend_.Shutdown();
    last_step_result_ = E_UNEXPECTED;
}

PhysicsObjectID DX12PhysicsWorld::CreateObject(const PhysicsObjectDesc& desc) {
    return registry_.Create(desc);
}
bool DX12PhysicsWorld::DestroyObject(PhysicsObjectID id) { return registry_.Destroy(id); }
PhysicsObjectState* DX12PhysicsWorld::GetState(PhysicsObjectID id) noexcept {
    return registry_.GetState(id);
}
const PhysicsObjectState* DX12PhysicsWorld::GetState(PhysicsObjectID id) const noexcept {
    return registry_.GetState(id);
}
const PhysicsObjectDesc* DX12PhysicsWorld::GetDesc(PhysicsObjectID id) const noexcept {
    return registry_.GetDesc(id);
}
std::uint32_t DX12PhysicsWorld::ObjectCount() const noexcept { return registry_.ActiveCount(); }

void DX12PhysicsWorld::Step(float fixed_delta_seconds) {
    last_step_result_ = backend_.Step(registry_, fixed_delta_seconds);
}

RaycastHit DX12PhysicsWorld::Raycast(const Ray& ray, const QueryFilter& filter) const {
    RaycastHit best{};
    const Gameplay::Vec3 direction = Normalize(ray.direction);
    if (Dot(direction,direction) < 0.5f || !std::isfinite(ray.max_distance) ||
        ray.max_distance <= 0.0f) return best;
    best.distance = ray.max_distance;
    for (const auto id : registry_.ActiveIDs()) {
        const auto* desc = registry_.GetDesc(id);
        const auto* state = registry_.GetState(id);
        if (!desc || !state || (desc->collision_layer & filter.layer_mask) == 0) continue;
        float distance = 0.0f;
        Gameplay::Vec3 normal{};
        const float radius = BoundingRadius(*desc);
        if (desc->shape == PhysicsShapeType::Plane) {
            if (std::abs(direction.y) < 1.0e-6f) continue;
            distance = (state->position.y - ray.origin.y) / direction.y;
            if (distance < 0.0f || distance > best.distance) continue;
            normal = direction.y < 0.0f ? Gameplay::Vec3{0,1,0} : Gameplay::Vec3{0,-1,0};
        } else {
            const Gameplay::Vec3 oc = Sub(ray.origin, state->position);
            const float b = Dot(oc, direction);
            const float c = Dot(oc, oc) - radius*radius;
            const float discriminant = b*b-c;
            if (discriminant < 0.0f) continue;
            distance = -b - std::sqrt(discriminant);
            if (distance < 0.0f) distance = -b + std::sqrt(discriminant);
            if (distance < 0.0f || distance > best.distance) continue;
            const Gameplay::Vec3 point{ray.origin.x+direction.x*distance,
                ray.origin.y+direction.y*distance,ray.origin.z+direction.z*distance};
            normal = Normalize(Sub(point,state->position));
        }
        best.hit = true;
        best.distance = distance;
        best.position = {ray.origin.x+direction.x*distance,
            ray.origin.y+direction.y*distance,ray.origin.z+direction.z*distance};
        best.normal = normal;
        best.object_id = PackID(id);
    }
    return best;
}

} // namespace XWe::Physics

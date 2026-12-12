#include "XWe/Physics/PhysicsObjectRegistry.hpp"

#include <cmath>
#include <stdexcept>

namespace XWe::Physics {

PhysicsObjectID PhysicsObjectRegistry::Create(const PhysicsObjectDesc& desc) {
    if (!std::isfinite(desc.mass) || !std::isfinite(desc.friction) ||
        !std::isfinite(desc.restitution) || desc.mass < 0.0f ||
        desc.friction < 0.0f || desc.restitution < 0.0f || desc.restitution > 1.0f) {
        throw std::invalid_argument("Physics object mass/material values must be non-negative");
    }
    if (desc.motion_type == PhysicsMotionType::Dynamic && desc.mass == 0.0f) {
        throw std::invalid_argument("Dynamic physics objects require positive mass");
    }
    if (!std::isfinite(desc.transform.position.x) || !std::isfinite(desc.transform.position.y) ||
        !std::isfinite(desc.transform.position.z)) {
        throw std::invalid_argument("Physics transform position must be finite");
    }
    if (desc.shape != PhysicsShapeType::Plane &&
        (!std::isfinite(desc.dimensions.x) || !std::isfinite(desc.dimensions.y) ||
         !std::isfinite(desc.dimensions.z) || desc.dimensions.x <= 0.0f ||
         desc.dimensions.y <= 0.0f || desc.dimensions.z <= 0.0f)) {
        throw std::invalid_argument("Primitive dimensions must be finite and positive");
    }
    if (desc.shape != PhysicsShapeType::Box && desc.shape != PhysicsShapeType::Sphere &&
        desc.shape != PhysicsShapeType::Capsule && desc.shape != PhysicsShapeType::Plane) {
        throw std::invalid_argument("Unknown PhysicsShapeType");
    }
    if (desc.shape == PhysicsShapeType::Plane &&
        desc.motion_type == PhysicsMotionType::Dynamic) {
        throw std::invalid_argument("Plane primitives must be static or kinematic");
    }

    std::uint32_t index = 0;
    if (!free_indices_.empty()) {
        index = free_indices_.back();
        free_indices_.pop_back();
    } else {
        if (slots_.size() >= UINT32_MAX) {
            throw std::overflow_error("PhysicsObjectID slot capacity exhausted");
        }
        index = static_cast<std::uint32_t>(slots_.size());
        slots_.emplace_back();
    }

    Slot& slot = slots_[index];
    slot.alive = true;
    slot.desc = desc;
    slot.state.position = desc.transform.position;
    slot.state.linear_velocity = {};
    slot.state.angular_velocity = {};
    ++active_count_;
    return {index, slot.generation};
}

bool PhysicsObjectRegistry::Destroy(PhysicsObjectID id) {
    Slot* slot = Find(id);
    if (slot == nullptr) {
        return false;
    }

    slot->alive = false;
    ++slot->generation;
    if (slot->generation == 0) {
        slot->generation = 1;
    }
    free_indices_.push_back(id.index);
    --active_count_;
    return true;
}

bool PhysicsObjectRegistry::IsAlive(PhysicsObjectID id) const noexcept {
    return Find(id) != nullptr;
}

const PhysicsObjectDesc* PhysicsObjectRegistry::GetDesc(PhysicsObjectID id) const noexcept {
    const Slot* slot = Find(id);
    return slot == nullptr ? nullptr : &slot->desc;
}

PhysicsObjectState* PhysicsObjectRegistry::GetState(PhysicsObjectID id) noexcept {
    Slot* slot = Find(id);
    return slot == nullptr ? nullptr : &slot->state;
}

const PhysicsObjectState* PhysicsObjectRegistry::GetState(PhysicsObjectID id) const noexcept {
    const Slot* slot = Find(id);
    return slot == nullptr ? nullptr : &slot->state;
}

std::vector<PhysicsGpuBody> PhysicsObjectRegistry::BuildGpuBodySnapshot() const {
    std::vector<PhysicsGpuBody> result(slots_.size());
    for (std::size_t i = 0; i < slots_.size(); ++i) {
        const Slot& slot = slots_[i];
        PhysicsGpuBody& body = result[i];
        if (!slot.alive) continue;
        body.position[0] = slot.state.position.x;
        body.position[1] = slot.state.position.y;
        body.position[2] = slot.state.position.z;
        body.inverse_mass = slot.desc.motion_type == PhysicsMotionType::Dynamic
            ? 1.0f / slot.desc.mass : 0.0f;
        const auto& d = slot.desc.dimensions;
        switch (slot.desc.shape) {
        case PhysicsShapeType::Sphere: body.radius = d.x; break;
        case PhysicsShapeType::Capsule: body.radius = d.x + d.y; break;
        case PhysicsShapeType::Box: body.radius = std::sqrt(d.x*d.x + d.y*d.y + d.z*d.z); break;
        case PhysicsShapeType::Plane: body.radius = -1.0f; break;
        }
        body.restitution = slot.desc.restitution;
        body.friction = slot.desc.friction;
        body.linear_velocity[0] = slot.state.linear_velocity.x;
        body.linear_velocity[1] = slot.state.linear_velocity.y;
        body.linear_velocity[2] = slot.state.linear_velocity.z;
    }
    return result;
}

void PhysicsObjectRegistry::ApplyGpuBodySnapshot(
    const PhysicsGpuBody* bodies, std::uint32_t count) noexcept {
    if (bodies == nullptr) return;
    const std::size_t limit = count < slots_.size() ? count : slots_.size();
    for (std::size_t i = 0; i < limit; ++i) {
        Slot& slot = slots_[i];
        if (!slot.alive || bodies[i].inverse_mass <= 0.0f) continue;
        slot.state.position = {bodies[i].position[0], bodies[i].position[1], bodies[i].position[2]};
        slot.state.linear_velocity = {bodies[i].linear_velocity[0], bodies[i].linear_velocity[1], bodies[i].linear_velocity[2]};
    }
}

std::vector<PhysicsObjectID> PhysicsObjectRegistry::ActiveIDs() const {
    std::vector<PhysicsObjectID> ids;
    ids.reserve(active_count_);
    for (std::uint32_t i = 0; i < slots_.size(); ++i) {
        if (slots_[i].alive) ids.push_back({i, slots_[i].generation});
    }
    return ids;
}

std::uint32_t PhysicsObjectRegistry::ActiveCount() const noexcept {
    return active_count_;
}

PhysicsObjectRegistry::Slot* PhysicsObjectRegistry::Find(PhysicsObjectID id) noexcept {
    if (!id.IsValid() || id.index >= slots_.size()) {
        return nullptr;
    }
    Slot& slot = slots_[id.index];
    return slot.alive && slot.generation == id.generation ? &slot : nullptr;
}

const PhysicsObjectRegistry::Slot* PhysicsObjectRegistry::Find(PhysicsObjectID id) const noexcept {
    if (!id.IsValid() || id.index >= slots_.size()) {
        return nullptr;
    }
    const Slot& slot = slots_[id.index];
    return slot.alive && slot.generation == id.generation ? &slot : nullptr;
}

} // namespace XWe::Physics

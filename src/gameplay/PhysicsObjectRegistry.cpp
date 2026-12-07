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

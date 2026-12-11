#include "XWe/Gameplay/World.hpp"

#include <limits>
#include <stdexcept>
#include <vector>

namespace XWe::Gameplay {

World::World() = default;
World::~World() = default;
World::World(World&&) noexcept = default;
World& World::operator=(World&&) noexcept = default;

EntityId World::CreateEntity() {
    std::uint32_t index = 0;
    if (!free_indices_.empty()) {
        index = free_indices_.back();
        free_indices_.pop_back();
    } else {
        if (slots_.size() >= UINT32_MAX) {
            throw std::overflow_error("World entity capacity exhausted");
        }
        index = static_cast<std::uint32_t>(slots_.size());
        slots_.emplace_back();
    }

    Slot& slot = slots_[index];
    slot.alive = true;
    ++alive_count_;
    return EntityId{index, slot.generation};
}

bool World::DestroyEntity(EntityId entity) {
    if (!IsAlive(entity)) {
        return false;
    }

    Slot& slot = slots_[entity.index];
    for (auto& entry : storages_) {
        entry.second->Erase(entity.index);
    }

    slot.alive = false;
    ++slot.generation;
    if (slot.generation == 0) {
        slot.generation = 1;
    }
    free_indices_.push_back(entity.index);
    --alive_count_;
    return true;
}

bool World::IsAlive(EntityId entity) const noexcept {
    if (!entity.IsValid() || entity.index >= slots_.size()) {
        return false;
    }
    const Slot& slot = slots_[entity.index];
    return slot.alive && slot.generation == entity.generation;
}

std::uint32_t World::EntityCount() const noexcept {
    return alive_count_;
}

void World::Clear() {
    for (auto& entry : storages_) {
        entry.second->Clear();
    }

    free_indices_.clear();
    for (std::uint32_t index = 0; index < slots_.size(); ++index) {
        Slot& slot = slots_[index];
        slot.alive = false;
        ++slot.generation;
        if (slot.generation == 0) {
            slot.generation = 1;
        }
        free_indices_.push_back(index);
    }
    alive_count_ = 0;
}

} // namespace XWe::Gameplay

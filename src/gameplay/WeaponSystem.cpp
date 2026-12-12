#include "xwe/gameplay/WeaponSystem.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <utility>

namespace xwe::gameplay {
namespace {
bool validId(std::string_view value) noexcept {
    if (value.empty()) return false;
    for (const unsigned char c : value) {
        if (!(std::isalnum(c) || c == '_' || c == '-' || c == '.')) return false;
    }
    return true;
}
}

WeaponSystem::WeaponSystem(WeaponConfig config)
    : config_(std::move(config)) {
    config_.magazineCapacity = std::max(1, config_.magazineCapacity);
    config_.initialReserve = std::max(0, config_.initialReserve);
    config_.secondsPerShot = std::max(0.01f, config_.secondsPerShot);
    config_.reloadSeconds = std::max(0.01f, config_.reloadSeconds);
    config_.burstCount = std::clamp(config_.burstCount, 1, 32);
    magazine_ = config_.magazineCapacity;
    reserve_ = config_.initialReserve;
}

bool WeaponSystem::setFireMode(FireMode mode) noexcept {
    if (mode == FireMode::Burst && config_.burstCount < 2) return false;
    mode_ = mode;
    return true;
}

bool WeaponSystem::setEnabled(bool enabled) noexcept {
    if (reloading_ && !enabled) return false;
    enabled_ = enabled;
    return true;
}

void WeaponSystem::setAiming(bool aiming) noexcept { aiming_ = aiming; }

void WeaponSystem::tick(float deltaSeconds) noexcept {
    if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0f) return;
    cooldown_ = std::max(0.0f, cooldown_ - deltaSeconds);
    if (!reloading_) return;
    reloadRemaining_ = std::max(0.0f, reloadRemaining_ - deltaSeconds);
    if (reloadRemaining_ <= 0.0f) {
        const int needed = config_.magazineCapacity - magazine_;
        const int transfer = std::min(needed, reserve_);
        magazine_ += transfer;
        reserve_ -= transfer;
        reloading_ = false;
    }
}

WeaponResult WeaponSystem::tryFire() noexcept {
    if (!enabled_) return WeaponResult::Disabled;
    if (reloading_) return WeaponResult::Reloading;
    if (cooldown_ > 0.0f) return WeaponResult::Cooldown;
    if (magazine_ <= 0) return WeaponResult::Empty;
    --magazine_;
    cooldown_ = config_.secondsPerShot;
    return WeaponResult::Fired;
}

bool WeaponSystem::setAmmo(int magazine, int reserve) noexcept {
    if (reloading_ || magazine < 0 || magazine > config_.magazineCapacity || reserve < 0) return false;
    magazine_ = magazine;
    reserve_ = reserve;
    return true;
}

bool WeaponSystem::setTiming(float secondsPerShot, float reloadSeconds) noexcept {
    if (!std::isfinite(secondsPerShot) || !std::isfinite(reloadSeconds) || secondsPerShot <= 0.0f || reloadSeconds <= 0.0f) return false;
    config_.secondsPerShot = secondsPerShot;
    config_.reloadSeconds = reloadSeconds;
    return true;
}

bool WeaponSystem::beginReload() noexcept {
    if (!enabled_ || reloading_ || magazine_ >= config_.magazineCapacity || reserve_ <= 0)
        return false;
    reloading_ = true;
    reloadRemaining_ = config_.reloadSeconds;
    return true;
}

bool WeaponSystem::cancelReload() noexcept {
    if (!reloading_) return false;
    reloading_ = false;
    reloadRemaining_ = 0.0f;
    return true;
}

bool WeaponSystem::setAttachment(std::string slot, std::string attachmentId) {
    if (!validId(slot) || !validId(attachmentId)) return false;
    attachments_[std::move(slot)] = std::move(attachmentId);
    return true;
}

bool WeaponSystem::removeAttachment(std::string_view slot) {
    return attachments_.erase(std::string(slot)) != 0;
}

bool WeaponSystem::hasAttachment(std::string_view slot) const {
    return attachments_.find(std::string(slot)) != attachments_.end();
}

const std::map<std::string, std::string>& WeaponSystem::attachments() const noexcept {
    return attachments_;
}

WeaponSnapshot WeaponSystem::snapshot() const noexcept {
    return {magazine_, reserve_, reloading_, aiming_, enabled_, mode_, cooldown_, reloadRemaining_};
}

} // namespace xwe::gameplay

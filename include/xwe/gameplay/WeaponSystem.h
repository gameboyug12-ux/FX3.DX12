#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <string_view>

namespace xwe::gameplay {

enum class FireMode : std::uint8_t { SemiAutomatic, Automatic, Burst };
enum class WeaponResult : std::uint8_t {
    Fired, Cooldown, Empty, Reloading, Disabled, InvalidState
};

struct WeaponConfig {
    std::string id;
    int magazineCapacity{30};
    int initialReserve{90};
    float secondsPerShot{0.12f};
    float reloadSeconds{2.1f};
    int burstCount{3};
};

struct WeaponSnapshot {
    int magazine{0};
    int reserve{0};
    bool reloading{false};
    bool aiming{false};
    bool enabled{false};
    FireMode fireMode{FireMode::SemiAutomatic};
    float cooldownRemaining{0.0f};
    float reloadRemaining{0.0f};
};

class WeaponSystem {
public:
    explicit WeaponSystem(WeaponConfig config);
    virtual ~WeaponSystem() = default;

    bool setFireMode(FireMode mode) noexcept;
    bool setEnabled(bool enabled) noexcept;
    void setAiming(bool aiming) noexcept;
    void tick(float deltaSeconds) noexcept;

    WeaponResult tryFire() noexcept;
    bool setAmmo(int magazine, int reserve) noexcept;
    bool setTiming(float secondsPerShot, float reloadSeconds) noexcept;
    bool beginReload() noexcept;
    bool cancelReload() noexcept;

    // Attachments are gameplay identifiers; asset loading/rendering is host-owned.
    bool setAttachment(std::string slot, std::string attachmentId);
    bool removeAttachment(std::string_view slot);
    bool hasAttachment(std::string_view slot) const;
    const std::map<std::string, std::string>& attachments() const noexcept;

    WeaponSnapshot snapshot() const noexcept;
    const WeaponConfig& config() const noexcept { return config_; }

private:
    WeaponConfig config_;
    int magazine_{0};
    int reserve_{0};
    bool reloading_{false};
    bool aiming_{false};
    bool enabled_{true};
    FireMode mode_{FireMode::SemiAutomatic};
    float cooldown_{0.0f};
    float reloadRemaining_{0.0f};
    std::map<std::string, std::string> attachments_;
};

} // namespace xwe::gameplay

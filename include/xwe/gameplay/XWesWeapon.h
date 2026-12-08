#pragma once

#include "xwe/gameplay/WeaponSystem.h"

#include <string_view>

namespace xwe::gameplay {

// Common polymorphic base for every engine weapon implementation.
// WeaponSystem provides shared ammo/reload/attachment mechanics.
class XWesWeapon : public WeaponSystem {
public:
    using WeaponSystem::WeaponSystem;
    ~XWesWeapon() override = default;
    virtual std::string_view className() const noexcept = 0;
};

class ScriptDefinedWeapon final : public XWesWeapon {
public:
    using XWesWeapon::XWesWeapon;
    std::string_view className() const noexcept override { return "ScriptDefinedWeapon"; }
};

class XWesPistol final : public XWesWeapon {
public:
    explicit XWesPistol(std::string id) : XWesWeapon(makeConfig(std::move(id))) {}
    std::string_view className() const noexcept override { return "XWesPistol"; }
private:
    static WeaponConfig makeConfig(std::string id) {
        WeaponConfig c; c.id=std::move(id); c.magazineCapacity=15; c.initialReserve=60;
        c.secondsPerShot=0.22f; c.reloadSeconds=1.45f; c.burstCount=1; return c;
    }
};

class XWesRifle final : public XWesWeapon {
public:
    explicit XWesRifle(std::string id) : XWesWeapon(makeConfig(std::move(id))) {}
    std::string_view className() const noexcept override { return "XWesRifle"; }
private:
    static WeaponConfig makeConfig(std::string id) {
        WeaponConfig c; c.id=std::move(id); c.magazineCapacity=30; c.initialReserve=120;
        c.secondsPerShot=0.095f; c.reloadSeconds=2.0f; c.burstCount=3; return c;
    }
};

class XWesShotgun final : public XWesWeapon {
public:
    explicit XWesShotgun(std::string id) : XWesWeapon(makeConfig(std::move(id))) {}
    std::string_view className() const noexcept override { return "XWesShotgun"; }
private:
    static WeaponConfig makeConfig(std::string id) {
        WeaponConfig c; c.id=std::move(id); c.magazineCapacity=8; c.initialReserve=40;
        c.secondsPerShot=0.72f; c.reloadSeconds=2.65f; c.burstCount=1; return c;
    }
};

class XWesSMG final : public XWesWeapon {
public:
    explicit XWesSMG(std::string id) : XWesWeapon(makeConfig(std::move(id))) {}
    std::string_view className() const noexcept override { return "XWesSMG"; }
private:
    static WeaponConfig makeConfig(std::string id) {
        WeaponConfig c; c.id=std::move(id); c.magazineCapacity=32; c.initialReserve=160;
        c.secondsPerShot=0.065f; c.reloadSeconds=1.8f; c.burstCount=3; return c;
    }
};

} // namespace xwe::gameplay

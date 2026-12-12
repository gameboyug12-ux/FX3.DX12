#pragma once

#include "xwe/gameplay/WeaponSystem.h"

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace xwe::gameplay {

// Abstract common weapon type. Concrete implementations are created through WeaponFactory.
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

// Type-name -> concrete C++ subclass. Applications can register their own weapon classes.
class WeaponFactory final {
public:
    using Creator = std::function<std::unique_ptr<XWesWeapon>(std::string)>;

    bool Register(std::string type, Creator creator) {
        if (type.empty() || !creator || creators_.contains(type)) return false;
        creators_.emplace(std::move(type), std::move(creator));
        return true;
    }

    void RegisterBuiltins() {
        Register("pistol", [](std::string id){ return std::make_unique<XWesPistol>(std::move(id)); });
        Register("rifle", [](std::string id){ return std::make_unique<XWesRifle>(std::move(id)); });
        Register("shotgun", [](std::string id){ return std::make_unique<XWesShotgun>(std::move(id)); });
        Register("smg", [](std::string id){ return std::make_unique<XWesSMG>(std::move(id)); });
        Register("script", [](std::string id){ WeaponConfig c; c.id=std::move(id); return std::make_unique<ScriptDefinedWeapon>(std::move(c)); });
    }

    std::unique_ptr<XWesWeapon> Create(std::string_view type, std::string id) const {
        auto it=creators_.find(std::string(type));
        return it==creators_.end() ? nullptr : it->second(std::move(id));
    }
    bool Contains(std::string_view type) const { return creators_.contains(std::string(type)); }
    std::vector<std::string> Types() const {
        std::vector<std::string> out; out.reserve(creators_.size());
        for (const auto& [name, creator] : creators_) { (void)creator; out.push_back(name); }
        return out;
    }
private:
    std::map<std::string, Creator, std::less<>> creators_;
};

} // namespace xwe::gameplay

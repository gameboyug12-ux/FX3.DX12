#include "XWe/Scripting/WeaponNatives.hpp"
#include "xwe/gameplay/XWesWeapon.h"
#include "xwe/gameplay/AmmoSystem.h"
#include "xwe/gameplay/BodyArmor.h"

#include <cmath>
#include <cstdint>
#include <string_view>

namespace XWe::Scripting {
namespace {
const std::string* stringArg(std::span<const ScriptValue> a, std::size_t i) {
    return i < a.size() ? std::get_if<std::string>(&a[i]) : nullptr;
}
const std::int64_t* intArg(std::span<const ScriptValue> a, std::size_t i) {
    return i < a.size() ? std::get_if<std::int64_t>(&a[i]) : nullptr;
}
const double* numberArg(std::span<const ScriptValue> a, std::size_t i) {
    return i < a.size() ? std::get_if<double>(&a[i]) : nullptr;
}
ScriptValue boolean(bool b) { return ScriptValue{b}; }
}

WeaponNativeBindings::WeaponNativeBindings() { factory.RegisterBuiltins(); }

xwe::gameplay::XWesWeapon* WeaponNativeBindings::Find(std::string_view id) noexcept {
    auto it = weapons.find(std::string(id));
    return it == weapons.end() ? nullptr : it->second.get();
}

bool WeaponNativeBindings::RegisterAll(NativeRegistry& r) {
    bool ok = true;
    auto add = [&](std::string name, NativeFunction fn) {
        ok = r.Register(std::move(name), std::move(fn)) && ok;
    };

    add("Armor.Create", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0), slot=stringArg(a,1); auto quality=intArg(a,2);
        if(!id||id->empty()||!slot||armorItems.contains(*id)||(quality&&(*quality<1||*quality>6))) return boolean(false);
        xwe::gameplay::ArmorConfig cfg; cfg.id=*id; if(quality) cfg.quality=static_cast<xwe::gameplay::ArmorQuality>(*quality-1);
        if(*slot=="head"){cfg.slot=xwe::gameplay::ArmorSlot::Head;armorItems.emplace(*id,std::make_unique<xwe::gameplay::XWesHelmet>(cfg));}
        else if(*slot=="torso"){cfg.slot=xwe::gameplay::ArmorSlot::Torso;armorItems.emplace(*id,std::make_unique<xwe::gameplay::XWesVest>(cfg));}
        else if(*slot=="arms"){cfg.slot=xwe::gameplay::ArmorSlot::Arms;armorItems.emplace(*id,std::make_unique<xwe::gameplay::XWesArmArmor>(cfg));}
        else if(*slot=="legs"){cfg.slot=xwe::gameplay::ArmorSlot::Legs;armorItems.emplace(*id,std::make_unique<xwe::gameplay::XWesLegArmor>(cfg));}
        else return boolean(false);
        return boolean(true);
    });
    add("Armor.Equip", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0);
        if(!id) return boolean(false);
        auto it=armorItems.find(*id); if(it==armorItems.end()) return boolean(false);
        return boolean(armorInventory.Equip(it->second->config().slot,*id));
    });
    add("Armor.Unequip", [this](auto a) -> ScriptValue {
        auto slot=stringArg(a,0); if(!slot) return boolean(false);
        if(*slot=="head") return boolean(armorInventory.Unequip(xwe::gameplay::ArmorSlot::Head));
        if(*slot=="torso") return boolean(armorInventory.Unequip(xwe::gameplay::ArmorSlot::Torso));
        if(*slot=="arms") return boolean(armorInventory.Unequip(xwe::gameplay::ArmorSlot::Arms));
        if(*slot=="legs") return boolean(armorInventory.Unequip(xwe::gameplay::ArmorSlot::Legs));
        return boolean(false);
    });
    add("Armor.ApplyDamage", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0); auto damage=numberArg(a,1); auto penetration=numberArg(a,2);
        if(!id||!damage) return ScriptValue{0.0};
        auto it=armorItems.find(*id); if(it==armorItems.end()) return ScriptValue{*damage};
        const float remaining=it->second->ApplyIncomingDamage(static_cast<float>(*damage),penetration?static_cast<float>(*penetration):0.0f);
        return ScriptValue{static_cast<double>(remaining)};
    });
    add("Armor.Repair", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0); auto amount=numberArg(a,1);
        if(!id||!amount) return boolean(false); auto it=armorItems.find(*id);
        return boolean(it!=armorItems.end()&&it->second->Repair(static_cast<float>(*amount)));
    });
    add("Armor.SetProtection", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0); auto value=numberArg(a,1);
        if(!id||!value) return boolean(false); auto it=armorItems.find(*id);
        return boolean(it!=armorItems.end()&&it->second->SetProtection(static_cast<float>(*value)));
    });
    add("Ammo.Add", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0), quality=intArg(a,1), rounds=intArg(a,2);
        if(!id||!quality||!rounds||*quality<1||*quality>6) return boolean(false);
        return boolean(ammoInventory.Add(*id,static_cast<xwe::gameplay::AmmoQuality>(*quality),static_cast<int>(*rounds)));
    });
    add("Ammo.Consume", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0), quality=intArg(a,1), rounds=intArg(a,2);
        if(!id||!quality||!rounds||*quality<1||*quality>6) return boolean(false);
        return boolean(ammoInventory.Consume(*id,static_cast<xwe::gameplay::AmmoQuality>(*quality),static_cast<int>(*rounds)));
    });
    add("Ammo.Count", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0), quality=intArg(a,1);
        if(!id||!quality||*quality<1||*quality>6) return ScriptValue{std::int64_t{0}};
        return ScriptValue{static_cast<std::int64_t>(ammoInventory.Count(*id,static_cast<xwe::gameplay::AmmoQuality>(*quality)))};
    });
    add("Weapon.Create", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0), type=stringArg(a,1);
        if(!id||id->empty()||!type||weapons.contains(*id)) return boolean(false);
        auto instance=factory.Create(*type,*id);
        if(!instance) return boolean(false);
        weapons.emplace(*id,std::move(instance));
        return boolean(true);
    });
    add("Weapon.Factory.HasType", [this](auto a) -> ScriptValue {
        auto type=stringArg(a,0); return boolean(type&&factory.Contains(*type));
    });
    add("Weapon.Register", [this](auto a) -> ScriptValue {
        auto id = stringArg(a, 0); if (!id || id->empty() || weapons.contains(*id)) return boolean(false);
        weapons.emplace(*id, factory.Create("script", *id));
        return boolean(true);
    });
    add("Weapon.SetFireMode", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0), mode=stringArg(a,1); auto* w=id?Find(*id):nullptr;
        if(!w||!mode) return boolean(false);
        using F=xwe::gameplay::FireMode;
        if(*mode=="semi") return boolean(w->setFireMode(F::SemiAutomatic));
        if(*mode=="auto") return boolean(w->setFireMode(F::Automatic));
        if(*mode=="burst") return boolean(w->setFireMode(F::Burst));
        return boolean(false);
    });
    add("Weapon.SetAmmo", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0); auto mag=intArg(a,1), reserve=intArg(a,2); auto* w=id?Find(*id):nullptr;
        return boolean(w&&mag&&reserve&&w->setAmmo(static_cast<int>(*mag),static_cast<int>(*reserve)));
    });
    add("Weapon.SetTiming", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0); auto shot=numberArg(a,1), reload=numberArg(a,2); auto* w=id?Find(*id):nullptr;
        return boolean(w&&shot&&reload&&w->setTiming(static_cast<float>(*shot),static_cast<float>(*reload)));
    });
    add("Weapon.Enable", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0); auto* w=id?Find(*id):nullptr; return boolean(w&&w->setEnabled(true));
    });
    add("Weapon.Disable", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0); auto* w=id?Find(*id):nullptr; return boolean(w&&w->setEnabled(false));
    });
    add("Weapon.Fire", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0); auto* w=id?Find(*id):nullptr;
        if(!w) return boolean(false);
        return boolean(w->tryFire()==xwe::gameplay::WeaponResult::Fired);
    });
    add("Weapon.Reload", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0); auto* w=id?Find(*id):nullptr; return boolean(w&&w->beginReload());
    });
    add("Weapon.Mods.BeginPreset", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0), preset=stringArg(a,1);
        if(!id||!preset||!Find(*id)) return boolean(false);
        activePresets[*id]=*preset; return boolean(true);
    });
    add("Weapon.Mods.SetSlot", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0), slot=stringArg(a,1), attachment=stringArg(a,2); auto* w=id?Find(*id):nullptr;
        return boolean(w&&slot&&attachment&&w->setAttachment(*slot,*attachment));
    });
    add("Weapon.Mods.Validate", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0); auto* w=id?Find(*id):nullptr;
        return boolean(w!=nullptr);
    });
    add("Weapon.Mods.ApplyPreset", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0); return boolean(id&&Find(*id)&&activePresets.contains(*id));
    });
    add("Weapon.BindInput", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0), input=stringArg(a,1), action=stringArg(a,2);
        if(!id||!input||!action||!Find(*id)) return boolean(false);
        inputBindings[*id][*input]=*action; return boolean(true);
    });
    add("Weapon.Aim", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0); auto* w=id?Find(*id):nullptr; if(!w) return boolean(false);
        w->setAiming(true); return boolean(true);
    });
    add("Weapon.StopAim", [this](auto a) -> ScriptValue {
        auto id=stringArg(a,0); auto* w=id?Find(*id):nullptr; if(!w) return boolean(false);
        w->setAiming(false); return boolean(true);
    });
    return ok;
}
} // namespace XWe::Scripting

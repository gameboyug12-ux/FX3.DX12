# Native Weapon System — 0.5.5_s

The special systems branch now contains a renderer-independent C++ weapon state module.

## Features
- Configurable magazine, reserve ammunition, shot interval, reload duration and burst metadata.
- Semi/automatic/burst mode enum (the low-level `tryFire()` is a single-shot primitive; input cadence/burst scheduling belongs to the gameplay controller).
- Fire gating for disabled, cooldown, empty magazine and reload state.
- Reload transfer and cancellation.
- Aim state and attachment-slot identifiers.
- Snapshot API for HUD, networking and script adapters.

## Polymorphic weapon classes\nEvery weapon implementation derives from `xwe::gameplay::XWesWeapon` (`include/xwe/gameplay/XWesWeapon.h`). It extends the shared `WeaponSystem` state/mechanics and exposes a virtual `className()` discriminator. Included archetypes: `XWesPistol`, `XWesRifle`, `XWesShotgun`, `XWesSMG`; script-created instances use `ScriptDefinedWeapon`, which also derives from `XWesWeapon`. Native bindings now store and return base-class pointers, so subclasses can be substituted polymorphically.\n\n## XWS native adapter
Registered names include `Weapon.Register`, `Weapon.SetFireMode`, `Weapon.SetAmmo`, `Weapon.SetTiming`, `Weapon.Enable/Disable`, `Weapon.Fire`, `Weapon.Reload`, `Weapon.Aim/StopAim`, `Weapon.BindInput`, and `Weapon.Mods.*`. Input binding and preset activation currently store validated logical metadata; they do not dispatch to a platform input system or apply mesh/material changes.

## API
Header: `include/xwe/gameplay/WeaponSystem.h`
Implementation: `src/gameplay/WeaponSystem.cpp`

Attachment IDs are logical metadata. Model/mesh attachment, recoil animation, audio, hit detection, ballistics, damage authority and replication are intentionally separate host systems and are not falsely represented as implemented here.

## Build/test
The module is added to `xwe_gameplay`; `xwe_script` includes `WeaponNatives.cpp` and links the gameplay module. Create a long-lived `XWe::Scripting::WeaponNativeBindings` instance and call `RegisterAll(registry)` before running weapon XWS scripts. Enable `XWE_BUILD_WEAPON_TESTS` to compile and register the smoke test. Windows/MSVC build and runtime test were not executed in this remote change.


## Weapon factory

```cpp
XWe::Scripting::WeaponNativeBindings bindings;
bindings.Factory().Register("laser", [](std::string id) {
    xwe::gameplay::WeaponConfig cfg;
    cfg.id = std::move(id);
    cfg.magazineCapacity = 50;
    return std::make_unique<MyLaserWeapon>(std::move(cfg));
});
```

The factory's built-in type keys are `pistol`, `rifle`, `shotgun`, `smg`, and `script`. XWS can create instances with `Weapon.Create("weapon_id", "rifle")`; `Weapon.Factory.HasType("rifle")` checks availability. The existing `Weapon.Register("weapon_id")` remains a compatibility shortcut for a script-defined weapon.


## Six-tier ammunition

`XWesAmmo` is a polymorphic base with six concrete C++ tier classes: `XWesAmmoQ1` through `XWesAmmoQ6`. Quality multipliers are applied by the ammo definition (damage, penetration, velocity, economy price). `AmmoFactory::Create(typeId, quality)` creates the concrete class, and `AmmoInventory` stores/consumes stacks by ammo type and quality. Script natives: `Ammo.Add(type, quality, rounds)`, `Ammo.Consume(type, quality, rounds)`, `Ammo.Count(type, quality)`. Quality tiers are 1–6; names are Training, Standard, Improved, Premium, Specialist, Prototype.


## Body armor

`XWesBodyArmor` provides durability, protection fraction, penetration interaction, mobility penalty and weight. Concrete slot classes are `XWesHelmet`, `XWesVest`, `XWesArmArmor`, and `XWesLegArmor`; `ArmorInventory` tracks equipped IDs by slot. Native calls include `Armor.Create(id, slot)`, `Armor.Equip(id)`, `Armor.Unequip(slot)`, `Armor.ApplyDamage(id, damage, penetration)`, `Armor.Repair(id, amount)`, and `Armor.SetProtection(id, fraction)`. This is a gameplay abstraction, not a real-world armor rating model; values are game tuning parameters.

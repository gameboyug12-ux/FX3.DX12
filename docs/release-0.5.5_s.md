# FX3 / XWe — Release 0.5.5_s

Special systems branch based on `release/0.5.4`.

## Script samples added
- `scripts/heist/heist_runtime.xws`: heist phase, crew requirement, alarm threshold, objectives and payout multiplier.
- `scripts/weapons/gun_mods.xws`: attachment preset slots and validation/apply flow.
- `scripts/weapons/ig_gun_system.xws`: weapon registration, fire-mode/ammo/timing setup and input binding.

## Integration contract
These are XWS integration samples and require the corresponding `Mission.Heist.*`,
`Weapon.Mods.*`, and `Weapon.*` native functions to be registered by the host runtime.
This branch does not claim that those native bindings, full ballistic simulation,
replication, anti-cheat validation, or production-ready heist gameplay have already
been implemented in the engine.

## Validation
No native build or runtime execution was performed for this branch.
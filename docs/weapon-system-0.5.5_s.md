# Native Weapon System — 0.5.5_s

The special systems branch now contains a renderer-independent C++ weapon state module.

## Features
- Configurable magazine, reserve ammunition, shot interval, reload duration and burst metadata.
- Semi/automatic/burst mode enum (the low-level `tryFire()` is a single-shot primitive; input cadence/burst scheduling belongs to the gameplay controller).
- Fire gating for disabled, cooldown, empty magazine and reload state.
- Reload transfer and cancellation.
- Aim state and attachment-slot identifiers.
- Snapshot API for HUD, networking and script adapters.

## API
Header: `include/xwe/gameplay/WeaponSystem.h`
Implementation: `src/gameplay/WeaponSystem.cpp`

Attachment IDs are logical metadata. Model/mesh attachment, recoil animation, audio, hit detection, ballistics, damage authority and replication are intentionally separate host systems and are not falsely represented as implemented here.

## Build/test
The module is added to `xwe_gameplay`. Enable `XWE_BUILD_WEAPON_TESTS` to compile and register the smoke test. Windows/MSVC build and runtime test were not executed in this remote change.

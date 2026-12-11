# XWe Euphoria-style character response

This is a gameplay-side procedural response controller, not a proprietary GTA/Euphoria clone or a complete active-ragdoll solver.

## Initial capabilities
- Per-character state and configurable joint drives (stiffness, damping, torque limits).
- Impact injection with impulse/severity and per-joint damage/drive weakening.
- Active, stagger, falling, recovering and limp response modes.
- Balance/reflex correction hints and animation/ragdoll blend weights.
- Stable host integration point: the game/physics layer owns body simulation and feeds measured state each fixed tick.

## Build
```sh
cmake -S . -B build -DXWE_BUILD_EUPHORIA_TESTS=ON
cmake --build build --target xwe_euphoria_smoke
ctest --test-dir build -R xwe_euphoria_response_smoke --output-on-failure
```

## Integration loop
1. Read character rigid-body/root, COM, velocity, ground contact and health from the physics backend.
2. Call `SetCharacterState` and deliver collision/weapon impulses with `ApplyImpact`.
3. Call `Update(fixedDt)` at a fixed physics tick (recommended 60–120 Hz).
4. Apply returned joint torque/drive outputs in the backend; blend animation using `poseBlend` / `ragdollBlend`.
5. Route `requestRecoveryAnimation` to a suitable authored recovery clip or a procedural get-up controller.

## What is not implemented yet
A production-grade active ragdoll needs a full articulated rigid-body skeleton, constraints, contact/friction solver, collision-aware torque application, muscle groups, pose-space animation, foot planting, stepping, stumble/brace behaviors, terrain-aware recovery, motion matching, and extensive tuning/QA. The controller here provides a first engine-owned control/state layer; it does not by itself produce GTA VI-level motion, nor does it replace the physics backend.

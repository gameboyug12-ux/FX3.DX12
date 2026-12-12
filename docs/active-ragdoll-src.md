# XWe Active Ragdoll (src implementation)

The actual implementation lives in:
- `src/animation/XWeEuphoriaController.cpp` — impact/reflex state machine and joint-drive output.
- `src/animation/XWeActiveRagdoll.cpp` — articulated body state, damped spring joint links, PD muscle torque drives, impulse/torque application, approximate diagonal inertia integration, gravity and ground-plane response.
- Public interfaces: `include/XWe/Animation/XWeEuphoriaController.hpp` and `XWeActiveRagdoll.hpp`.

The default rig contains pelvis, torso, head, paired upper/lower arms and paired thigh/shin/foot bodies. Fixed-step integration is intended to be called by gameplay/physics at 60–120 Hz.

Build smoke test:
```sh
cmake -S . -B build -DXWE_BUILD_EUPHORIA_TESTS=ON
cmake --build build --target xwe_euphoria_smoke
ctest --test-dir build -R xwe_euphoria_response_smoke --output-on-failure
```

This is a source-level prototype with a simplified spring-link and ground-plane solver, not a production constraint/contact solver or a GTA VI-equivalent system. Replace/bridge its joint forces and collision response with the engine's full physics backend for production use.

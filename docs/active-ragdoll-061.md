# Active ragdoll: 0.6.1 foundation

The 13-body CPU prototype integrates linear and angular state, bounded pose drives, spring links and a flat ground plane. Its impact input applies both linear and angular impulse; body impacts map to the corresponding reflex joint. Queued external torques are consumed once by the next valid physics step. Limp mode disables pose drives. Grounded means at least one enabled body has plane contact (not necessarily a foot contact).

Use a fixed timestep (120 Hz recommended), call `ApplyImpulse` with a world-space contact point and queue `ApplyTorque` before `Step`. `Step` caps dt at 1/30 s and discards time above that cap: the host must accumulate and step fixed increments. Physics and rendering remain the host's responsibility. Torque output is an approximation based on axis-aligned box inertia and Euler angles.

Run the isolated regression without building unrelated modules:

```sh
cmake -S . -B build -DXWE_ENABLE_LUA54=OFF -DXWE_BUILD_EUPHORIA_TESTS=ON
cmake --build build --target xwe_active_ragdoll_regression
ctest --test-dir build -R '^xwe_active_ragdoll_regression$' --output-on-failure
```

This is an experimental foundation, not a finished Euphoria-equivalent system. Links retain world-space rest offsets and do not enforce rotational joint limits; contacts are ground-plane only. Physics-backend integration, stable articulated constraints, collision and friction against world geometry, skeletal pose output and skinning, support-polygon balance, stepping, bracing, get-up animations and integration tests are still required. The broader pre-existing Windows build and human biomechanics modules have independent build errors and have not been validated by this isolated test.

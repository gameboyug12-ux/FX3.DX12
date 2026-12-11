# Runtime tick, OBJ/PNG assets, and character hit simulation

- `XWeCharacterSimulation::Tick(frameDelta)` is an accumulator-driven 120 Hz fixed-step owner. Game 0 calls it before rendering; FixedTick drains impacts, advances neural state, applies nerve routing to biomechanics, then bridges motor outputs to the active ragdoll.
- Projectile points/directions are converted world-to-character space using the character translation and yaw. A nearest semantic bone-node resolver identifies the region and impact events are queued for fixed-step processing.
- Damage absorption and energy-to-trauma currently are **prototype gameplay heuristics**, not a calibrated ballistic/medical model. Replace with layered material tracing and tuned tissue parameters.
- Hit resolution currently uses nearest bone-node positions, not skinned-mesh triangle ray tests or capsule/BVH volumes. The OBJ triangle-soup loader is a base for adding a spatial acceleration structure.
- OBJ supports v/vt/vn, negative indices and polygon fan triangulation; it emits a non-indexed triangle list and computes missing face normals.
- PNG decoding uses libpng if found by CMake. Without it, xwe_assets still builds and the loader returns an explicit unsupported error; no third-party library is vendored.
- Build shared DLL target `xwe_assets`; character runtime is compiled into `xwe_gameplay` and linked into Game 0.

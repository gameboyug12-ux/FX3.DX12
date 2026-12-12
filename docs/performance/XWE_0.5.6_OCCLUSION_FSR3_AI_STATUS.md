# Occlusion / FSR3 / AI status (0.5.6_s)

## Occlusion
Current branch builds a mipmapped HZB depth pyramid. This commit adds a reusable
temporal visibility state contract (visible/occluded/uncertain, conservative restore).
It does NOT implement screen-space projected AABB tests, depth sampling/epsilon rules,
GPU compaction of ExecuteIndirect arguments, or integrate those with renderer draw submission.
Those require the engine's actual scene object/bounds and indirect-buffer ownership interfaces.
Never cull bounds intersecting the near plane or whose projection is uncertain.

## FSR3 / Frame Generation
Adds a compile-time input/capability contract, not AMD SDK implementation. Actual FSR3
upscaling and FG require compatible FidelityFX SDK headers/libs/runtime, context creation,
DX12 resource registration, motion-vector/depth conventions, reactive masks, camera jitter,
frame pacing/present integration and feature checks. Existing FSR3Loader alone is a DLL/export
loader and cannot be represented as functioning FG.

## AI
There is no publicly verified GTA VI beta engine source or implementation specification.
"AI like GTA VI" is not a concrete API. This branch does not claim proprietary GTA VI AI.
A practical engine-side foundation is NPC behavior trees/utility scoring, navigation,
crowd LOD, perception and simulation budgets; must be integrated with the actual gameplay AI.

## Verification
This is scaffolding/contracts only; build and GPU validation remain required on Windows/MSVC,
DXC and a supported D3D12 GPU. No FPS or visual-quality claims.

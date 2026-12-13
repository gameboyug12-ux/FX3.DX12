# XWS Mission Presentation & Cinematic Native API — v1

Status: **schema/design contract only**. This repository branch does not currently contain an XWS VM/native dispatcher or cinematic playback service. XML declarations below describe the intended integration and are not yet executable engine calls.

## Supported mission-directed presentation concepts

- Play a named animation on a stable actor/entity handle.
- Play a cinematic sequence/cutscene asset by content ID.
- Blend to/from gameplay camera; optionally use a named camera track.
- Queue presentation requests rather than recursively invoking callbacks.
- Wait on opaque playback handles and receive completion/interruption events.
- Stop/skip only when mission policy and sequence metadata permit.
- Use subtitles/audio cues as authored sequence tracks; scripts should not drive raw audio/video file paths.

## Proposed native IDs

| Native ID | Request | Result |
|---|---|---|
| `xwe.presentation.animation.play` | entity handle, animation asset ID, playback options | opaque playback handle |
| `xwe.presentation.animation.stop` | playback handle, fade duration | status |
| `xwe.cinematic.play` | cinematic asset ID, playback policy | sequence handle |
| `xwe.cinematic.stop` | sequence handle, reason/policy | status |
| `xwe.presentation.await` | playback/sequence handle, timeout | completion state (yieldable VM op; never block render thread) |
| `xwe.presentation.camera.set_mode` | mode enum, camera-track asset ID | status |
| `xwe.mission.event.emit` | bounded event ID/payload | queued event |

IDs and signatures are proposed, not exported or registered yet.

## XML example

```xml
<Presentation>
  <Cinematics>
    <Cinematic id="cin.intro" asset="cinematics/intro.sequence"
               skippable="true" resumePolicy="return_to_gameplay"/>
  </Cinematics>
  <Animations>
    <Animation id="anim.hero.greet" asset="characters/hero/greet.anim"
               skeleton="humanoid_v2"/>
  </Animations>
</Presentation>
```

Within mission XWS script logic, authored intent should call the registry by stable ID and content ID; it must not pass filesystem paths or native addresses. The sequence asset should own shot timing, camera cuts, animation tracks, audio, subtitles and transitions, with mission scripts orchestrating when to start and what gameplay event follows.

## Mission package capabilities

```xml
<NativeApi abi="1">
  <Require id="xwe.presentation.animation.play" version="1"
           capability="presentation.animation"/>
  <Require id="xwe.cinematic.play" version="1"
           capability="presentation.cinematic"/>
  <Require id="xwe.presentation.await" version="1"
           capability="presentation.await"/>
</NativeApi>
```

## Runtime requirements before claiming implementation

1. Asset catalog resolves content IDs to signed/validated engine asset records (no arbitrary paths).
2. Animation service validates skeleton compatibility, entity lifetime and blend parameters.
3. Cinematic sequencer supports tracks, timeline, camera, audio, subtitles, animation, transitions and skip/abort policy.
4. Playback requests are asynchronous handles; VM yields on await and resumes through queued events.
5. Define pause, save/load, network authority, interruption/death, scene unload and mission failure behavior.
6. Capability policy, quotas, handle validation and versioned ABI checks.
7. Tests: invalid assets/handles, cancellation, sequence completion, skip, timeout, scene teardown and re-entrant event prevention.

No VM/native call may block the game/render thread while waiting for a cinematic. Treat XML and XWS scripts as untrusted input.


## Function-style API (mission-facing)

For script authors, expose the registry entries through typed XWS functions rather than requiring raw native-ID strings at each call site. The signatures below are the proposed public surface; exact XWS syntax must be finalized with the VM/compiler.

```c
// Animation playback
PlaybackHandle PlayAnimation(EntityHandle actor, AnimationId animation,
                            AnimationPlayOptions options);
Status StopAnimation(PlaybackHandle playback, float fadeSeconds);
bool IsAnimationPlaying(PlaybackHandle playback);

// Cinematic / cutscene control
SequenceHandle PlayCutscene(CinematicId cinematic, CutsceneOptions options);
Status StopCutscene(SequenceHandle sequence, CutsceneStopReason reason);
Status SkipCutscene(SequenceHandle sequence);
bool IsCutscenePlaying(SequenceHandle sequence);

// Async coordination — yields the mission coroutine, never blocks a game/render thread
AwaitResult AwaitPresentation(PresentationHandle handle, uint timeoutMs);
Status SetMissionCameraMode(CameraMode mode, CameraTrackId track);
Status EmitMissionEvent(EventId eventId, EventPayload payload);
```

### Function-to-native mapping

| Mission function | Registered native ID |
|---|---|
| `PlayAnimation` | `xwe.presentation.animation.play` |
| `StopAnimation` | `xwe.presentation.animation.stop` |
| `IsAnimationPlaying` | proposed query native (add `xwe.presentation.animation.is_playing`) |
| `PlayCutscene` | `xwe.cinematic.play` |
| `StopCutscene` | `xwe.cinematic.stop` |
| `SkipCutscene` | proposed `xwe.cinematic.skip` |
| `IsCutscenePlaying` | proposed `xwe.cinematic.is_playing` |
| `AwaitPresentation` | `xwe.presentation.await` |
| `SetMissionCameraMode` | `xwe.presentation.camera.set_mode` |
| `EmitMissionEvent` | `xwe.mission.event.emit` |

All handles are opaque, generation-checked and scoped to the active mission/world. Options use typed structs/enums (not arbitrary strings); invalid/stale handles return status codes. `AwaitPresentation` is coroutine/yield based and must support timeout, cancellation and interruption. The query/skip native IDs are additions to the proposal and require registration plus capability declarations.

**Implementation status remains design-only:** these function names are API proposals, not currently callable XWS functions or compiled engine exports.

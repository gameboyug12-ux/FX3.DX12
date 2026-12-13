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

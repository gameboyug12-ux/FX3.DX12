# XWe Audio System

The first native audio module lives in `xwe_audio` and is independent from the renderer. It exposes the public C++ interface at `<XWe/Audio/AudioEngine.hpp>`.

## Initial implementation
- PCM WAV loading (8/16/24/32-bit integer and 32-bit IEEE float).
- Multiple concurrently mixed voices, unique playback handles, pause/stop, looping, pitch and per-voice volume.
- Music, SFX, ambient and UI buses, plus master volume.
- Basic 3D distance attenuation and stereo panning using the listener transform.
- Windows shared-mode WASAPI output.

## Example

```cpp
#include <XWe/Audio/AudioEngine.hpp>

XWe::Audio::AudioEngine audio;
XWe::Audio::AudioSettings settings;
settings.masterVolume = 0.85f;
if (audio.Initialize(settings)) {
    audio.LoadSound("menu.music", "assets/audio/menu.wav");
    XWe::Audio::SoundOptions music;
    music.bus = XWe::Audio::AudioBus::Music;
    music.loop = true;
    const auto handle = audio.Play("menu.music", music);
    // Keep audio alive while the game runs.
    audio.Stop(handle);
    audio.Shutdown();
}
```

## Limitations
The initial output backend is Windows WASAPI. Other platforms return false from Initialize until their output backend is implemented. WAV extensible and compressed formats (MP3, AAC, Vorbis, FLAC) are not supported in this first step.

## Eight OGG music stems

`XWeTrack` is a final C++ class for one independently controllable stem.
`XWeTrackSet` owns exactly eight tracks (indices 0–7), and each can load one
OGG/Vorbis file. OGG decoding is enabled when CMake finds libvorbisfile
(`Vorbis::vorbisfile` or pkg-config's `vorbisfile`); without it, WAV remains
available and loading OGG returns false.

```cpp
XWe::Audio::AudioEngine audio;
if (audio.Initialize()) {
    XWe::Audio::XWeTrackSet stems(audio);
    stems.Load({ "music/track0.ogg", "music/track1.ogg", "music/track2.ogg",
                 "music/track3.ogg", "music/track4.ogg", "music/track5.ogg",
                 "music/track6.ogg", "music/track7.ogg" });
    stems.PlayAll(true);
    stems.SetTrackVolume(2, 0.65f);
    stems.SetTrackMuted(5, true);
    // ...
    stems.StopAll();
    audio.Shutdown();
}
```

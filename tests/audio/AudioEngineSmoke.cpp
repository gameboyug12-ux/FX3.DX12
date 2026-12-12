#include <XWe/Audio/AudioEngine.hpp>
#include <cassert>

int main() {
    XWe::Audio::AudioEngine audio;
    assert(!audio.IsInitialized());
    assert(!audio.LoadSound("missing", "missing.wav"));
    assert(audio.Play("missing") == XWe::Audio::InvalidAudioHandle);
    audio.StopAll();
    audio.SetMasterVolume(0.5f);
    audio.SetBusVolume(XWe::Audio::AudioBus::Music, 0.25f);
    audio.SetListener({0,0,0}, {0,0,1}, {0,1,0});
    return 0;
}

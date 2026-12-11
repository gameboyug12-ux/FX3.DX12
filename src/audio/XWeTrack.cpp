#include <XWe/Audio/XWeTrack.hpp>
#include <algorithm>
#include <stdexcept>

namespace XWe::Audio {
XWeTrack::XWeTrack(AudioEngine& engine, std::uint8_t index)
    : engine_(engine), index_(index), assetId_("music.track." + std::to_string(index)) {}
XWeTrack::~XWeTrack() { Stop(); engine_.UnloadSound(assetId_); }

bool XWeTrack::LoadOgg(const std::string& path) {
    Stop();
    if (!engine_.LoadSound(assetId_, path)) return false;
    filePath_ = path;
    return true;
}
bool XWeTrack::Play(bool loop) {
    Stop();
    SoundOptions options;
    options.bus = AudioBus::Music;
    options.loop = loop;
    options.volume = muted_ ? 0.0f : volume_;
    handle_ = engine_.Play(assetId_, options);
    return handle_ != InvalidAudioHandle;
}
void XWeTrack::Pause(bool paused) noexcept { if (handle_) engine_.SetPaused(handle_, paused); }
void XWeTrack::Stop() noexcept {
    if (handle_ != InvalidAudioHandle) engine_.Stop(handle_);
    handle_ = InvalidAudioHandle;
}
void XWeTrack::SetVolume(float volume) noexcept {
    volume_ = std::clamp(volume, 0.0f, 1.0f);
    if (handle_) engine_.SetVolume(handle_, muted_ ? 0.0f : volume_);
}
void XWeTrack::SetMuted(bool muted) noexcept {
    muted_ = muted;
    if (handle_) engine_.SetVolume(handle_, muted_ ? 0.0f : volume_);
}
bool XWeTrack::IsPlaying() const noexcept { return handle_ && engine_.IsPlaying(handle_); }

XWeTrackSet::XWeTrackSet(AudioEngine& engine)
    : tracks_{XWeTrack(engine,0), XWeTrack(engine,1), XWeTrack(engine,2), XWeTrack(engine,3),
              XWeTrack(engine,4), XWeTrack(engine,5), XWeTrack(engine,6), XWeTrack(engine,7)} {}
bool XWeTrackSet::Load(const std::array<std::string,8>& files) {
    bool success = true;
    for (std::size_t i=0; i<tracks_.size(); ++i)
        success = tracks_[i].LoadOgg(files[i]) && success;
    return success;
}
bool XWeTrackSet::PlayAll(bool loop) {
    bool success = true;
    for (auto& track : tracks_) success = track.Play(loop) && success;
    return success;
}
void XWeTrackSet::PauseAll(bool paused) noexcept { for (auto& t:tracks_) t.Pause(paused); }
void XWeTrackSet::StopAll() noexcept { for (auto& t:tracks_) t.Stop(); }
void XWeTrackSet::SetTrackVolume(std::uint8_t i,float v) noexcept { if(i<8) tracks_[i].SetVolume(v); }
void XWeTrackSet::SetTrackMuted(std::uint8_t i,bool m) noexcept { if(i<8) tracks_[i].SetMuted(m); }
XWeTrack& XWeTrackSet::Get(std::uint8_t i) { if(i>=8) throw std::out_of_range("XWeTrack index must be 0..7"); return tracks_[i]; }
const XWeTrack& XWeTrackSet::Get(std::uint8_t i) const { if(i>=8) throw std::out_of_range("XWeTrack index must be 0..7"); return tracks_[i]; }
} // namespace XWe::Audio

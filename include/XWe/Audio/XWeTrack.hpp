#pragma once

#include <XWe/Audio/AudioEngine.hpp>
#include <array>
#include <string>
#include <memory>

namespace XWe::Audio {

// One independently controllable music stem/track. OGG/Vorbis assets are decoded
// by xwe_audio when built with libvorbisfile.
class XWeTrack final {
public:
    explicit XWeTrack(AudioEngine& engine, std::uint8_t index);
    ~XWeTrack();
    XWeTrack(const XWeTrack&) = delete;
    XWeTrack& operator=(const XWeTrack&) = delete;

    bool LoadOgg(const std::string& filePath);
    bool Play(bool loop = true);
    void Pause(bool paused = true) noexcept;
    void Stop() noexcept;
    void SetVolume(float volume) noexcept;
    void SetMuted(bool muted) noexcept;
    [[nodiscard]] bool IsPlaying() const noexcept;
    [[nodiscard]] std::uint8_t Index() const noexcept { return index_; }
    [[nodiscard]] const std::string& AssetId() const noexcept { return assetId_; }

private:
    AudioEngine& engine_;
    std::uint8_t index_;
    std::string assetId_;
    std::string filePath_;
    AudioHandle handle_ = InvalidAudioHandle;
    float volume_ = 1.0f;
    bool muted_ = false;
};

// Fixed eight-stem controller: each slot owns one XWeTrack and one OGG asset.
class XWeTrackSet final {
public:
    explicit XWeTrackSet(AudioEngine& engine);
    bool Load(const std::array<std::string, 8>& oggFiles);
    bool PlayAll(bool loop = true);
    void PauseAll(bool paused = true) noexcept;
    void StopAll() noexcept;
    void SetTrackVolume(std::uint8_t track, float volume) noexcept;
    void SetTrackMuted(std::uint8_t track, bool muted) noexcept;
    [[nodiscard]] XWeTrack& Get(std::uint8_t track);
    [[nodiscard]] const XWeTrack& Get(std::uint8_t track) const;
private:
    std::array<std::unique_ptr<XWeTrack>, 8> tracks_;
};

} // namespace XWe::Audio

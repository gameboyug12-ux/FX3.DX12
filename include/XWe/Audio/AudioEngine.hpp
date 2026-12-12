#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <XWe/ModuleApi.h>

namespace XWe::Audio {

using AudioHandle = std::uint32_t;
inline constexpr AudioHandle InvalidAudioHandle = 0;

enum class AudioBus : std::uint8_t { Sfx, Music, Ambient, UI };

struct AudioSettings {
    std::uint32_t sampleRate = 48000;
    std::uint16_t channels = 2;
    float masterVolume = 1.0f;
    float sfxVolume = 1.0f;
    float musicVolume = 0.8f;
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct SoundOptions {
    AudioBus bus = AudioBus::Sfx;
    float volume = 1.0f;
    float pitch = 1.0f;
    bool loop = false;
    bool spatial = false;
    Vec3 position{};
    float minDistance = 1.0f;
    float maxDistance = 100.0f;
};

class XWE_DX_API AudioEngine final {
public:
    AudioEngine();
    ~AudioEngine();
    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;
    AudioEngine(AudioEngine&&) noexcept;
    AudioEngine& operator=(AudioEngine&&) noexcept;

    // Initializes the platform audio device. Call once before loading or playback.
    bool Initialize(const AudioSettings& settings = {});
    void Shutdown() noexcept;
    [[nodiscard]] bool IsInitialized() const noexcept;

    // Loads uncompressed PCM WAV (8/16/24/32-bit integer or 32-bit float).
    bool LoadSound(const std::string& assetId, const std::string& filePath);
    void UnloadSound(const std::string& assetId) noexcept;

    AudioHandle Play(const std::string& assetId, const SoundOptions& options = {});
    void Stop(AudioHandle handle) noexcept;
    void StopAll() noexcept;
    void SetPaused(AudioHandle handle, bool paused) noexcept;
    void SetVolume(AudioHandle handle, float volume) noexcept;
    void SetBusVolume(AudioBus bus, float volume) noexcept;
    void SetMasterVolume(float volume) noexcept;
    void SetListener(const Vec3& position, const Vec3& forward, const Vec3& up) noexcept;
    [[nodiscard]] bool IsPlaying(AudioHandle handle) const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace XWe::Audio

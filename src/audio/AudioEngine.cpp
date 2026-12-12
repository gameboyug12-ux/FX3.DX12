#include <XWe/Audio/AudioEngine.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <limits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <utility>
#include <cctype>
#ifdef XWE_HAS_VORBISFILE
#include <vorbis/vorbisfile.h>
#endif

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <Audioclient.h>
#include <Mmdeviceapi.h>
#include <Functiondiscoverykeys_devpkey.h>
#include <wrl/client.h>
#include <ksmedia.h>
#pragma comment(lib, "ole32.lib")
#endif

namespace XWe::Audio {
namespace {
struct Clip {
    std::uint32_t sampleRate = 0;
    std::uint16_t channels = 0;
    std::vector<float> samples; // interleaved, normalized float
};

template<class T>
bool ReadLE(std::istream& in, T& value) {
    std::array<unsigned char, sizeof(T)> bytes{};
    if (!in.read(reinterpret_cast<char*>(bytes.data()), bytes.size())) return false;
    value = 0;
    for (std::size_t i = 0; i < bytes.size(); ++i)
        value |= static_cast<T>(bytes[i]) << (i * 8);
    return true;
}

bool LoadWavPcm(const std::string& path, Clip& clip) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    char riff[4]{}, wave[4]{};
    std::uint32_t riffSize = 0;
    file.read(riff, 4);
    if (!ReadLE(file, riffSize)) return false;
    file.read(wave, 4);
    if (!file || std::memcmp(riff, "RIFF", 4) != 0 ||
        std::memcmp(wave, "WAVE", 4) != 0) return false;

    std::uint16_t format = 0, channels = 0, bits = 0, blockAlign = 0;
    std::uint32_t rate = 0;
    std::vector<unsigned char> data;
    while (file && (!format || data.empty())) {
        char id[4]{};
        std::uint32_t size = 0;
        file.read(id, 4);
        if (!file || !ReadLE(file, size)) break;
        if (size > 256u * 1024u * 1024u) return false;
        if (std::memcmp(id, "fmt ", 4) == 0) {
            std::uint32_t byteRate = 0;
            if (size < 16 || !ReadLE(file, format) || !ReadLE(file, channels) ||
                !ReadLE(file, rate) || !ReadLE(file, byteRate) ||
                !ReadLE(file, blockAlign) || !ReadLE(file, bits)) return false;
            if (size > 16) file.seekg(static_cast<std::streamoff>(size - 16), std::ios::cur);
        } else if (std::memcmp(id, "data", 4) == 0) {
            data.resize(size);
            if (!file.read(reinterpret_cast<char*>(data.data()), size)) return false;
        } else {
            file.seekg(static_cast<std::streamoff>(size), std::ios::cur);
        }
        if (size & 1u) file.seekg(1, std::ios::cur);
    }
    if (format == 0xFFFE) return false; // extensible format is intentionally rejected in v1
    if ((format != 1 && format != 3) || channels == 0 || channels > 8 ||
        rate < 8000 || rate > 192000 || (bits != 8 && bits != 16 && bits != 24 && bits != 32) ||
        (format == 3 && bits != 32) || blockAlign == 0 ||
        blockAlign != channels * (bits / 8) || data.empty() ||
        data.size() % blockAlign != 0) return false;

    const std::size_t count = data.size() / (bits / 8);
    clip.samples.resize(count);
    const unsigned char* p = data.data();
    for (std::size_t i = 0; i < count; ++i) {
        float sample = 0.0f;
        if (format == 3) {
            std::memcpy(&sample, p, sizeof(float));
        } else if (bits == 8) {
            sample = (static_cast<int>(*p) - 128) / 128.0f;
        } else if (bits == 16) {
            const auto v = static_cast<std::int16_t>(p[0] | (p[1] << 8));
            sample = static_cast<float>(v) / 32768.0f;
        } else if (bits == 24) {
            std::int32_t v = static_cast<std::int32_t>(p[0] | (p[1] << 8) | (p[2] << 16));
            if (v & 0x800000) v |= ~0xFFFFFF;
            sample = static_cast<float>(v) / 8388608.0f;
        } else {
            const std::uint32_t raw = static_cast<std::uint32_t>(p[0]) |
                (static_cast<std::uint32_t>(p[1]) << 8) |
                (static_cast<std::uint32_t>(p[2]) << 16) |
                (static_cast<std::uint32_t>(p[3]) << 24);
            sample = static_cast<float>(static_cast<std::int32_t>(raw)) / 2147483648.0f;
        }
        if (!std::isfinite(sample)) sample = 0.0f;
        clip.samples[i] = std::clamp(sample, -1.0f, 1.0f);
        p += bits / 8;
    }
    clip.sampleRate = rate;
    clip.channels = channels;
    return true;
}


#ifdef XWE_HAS_VORBISFILE
bool LoadOggVorbis(const std::string& path, Clip& clip) {
    OggVorbis_File vf{};
    if (ov_fopen(path.c_str(), &vf) != 0) return false;
    vorbis_info* info = ov_info(&vf, -1);
    if (!info || info->channels < 1 || info->channels > 8 || info->rate < 8000 || info->rate > 192000) {
        ov_clear(&vf); return false;
    }
    clip.channels = static_cast<std::uint16_t>(info->channels);
    clip.sampleRate = static_cast<std::uint32_t>(info->rate);
    std::array<char, 16384> buffer{};
    int bitstream = 0;
    long bytes = 0;
    do {
        bytes = ov_read(&vf, buffer.data(), static_cast<int>(buffer.size()), 0, 2, 1, &bitstream);
        if (bytes > 0) {
            const auto old = clip.samples.size();
            clip.samples.resize(old + static_cast<std::size_t>(bytes / 2));
            for (std::size_t i=0; i<static_cast<std::size_t>(bytes/2); ++i) {
                std::int16_t sample = 0;
                std::memcpy(&sample, buffer.data() + i*2, 2);
                clip.samples[old+i] = static_cast<float>(sample) / 32768.0f;
            }
        }
    } while (bytes > 0);
    ov_clear(&vf);
    return !clip.samples.empty() && clip.samples.size() % clip.channels == 0;
}
#endif

float Clamp01(float v) { return std::isfinite(v) ? std::clamp(v, 0.0f, 1.0f) : 0.0f; }
}

struct AudioEngine::Impl {
    struct Voice {
        AudioHandle handle = InvalidAudioHandle;
        std::shared_ptr<Clip> clip;
        SoundOptions options{};
        double cursor = 0.0;
        bool paused = false;
    };

    AudioSettings settings{};
    mutable std::mutex mutex;
    std::unordered_map<std::string, std::shared_ptr<Clip>> clips;
    std::vector<Voice> voices;
    std::atomic<AudioHandle> nextHandle{1};
    std::array<float, 4> busVolumes{1.0f, 0.8f, 0.8f, 1.0f};
    bool initialized = false;
    std::atomic<bool> stopping{false};
    bool comInitialized = false;
    bool outputFloat = false;
    std::thread mixer;
    Vec3 listener{}, forward{0.0f, 0.0f, 1.0f}, up{0.0f, 1.0f, 0.0f};
#ifdef _WIN32
    Microsoft::WRL::ComPtr<IAudioClient> audioClient;
    Microsoft::WRL::ComPtr<IAudioRenderClient> renderClient;
    HANDLE audioEvent = nullptr;
    UINT32 bufferFrames = 0;
    WAVEFORMATEX* mixFormat = nullptr;
#endif

    float BusVolume(AudioBus bus) const {
        const auto index = static_cast<std::size_t>(bus);
        return index < busVolumes.size() ? busVolumes[index] : 0.0f;
    }

    void Mix(float* output, std::size_t frames, std::uint16_t outChannels) {
        std::fill(output, output + frames * outChannels, 0.0f);
        std::lock_guard lock(mutex);
        for (auto it = voices.begin(); it != voices.end();) {
            auto& voice = *it;
            if (!voice.clip || voice.paused) { ++it; continue; }
            const auto& clip = *voice.clip;
            const double step = static_cast<double>(clip.sampleRate) /
                settings.sampleRate * std::clamp(static_cast<double>(voice.options.pitch), 0.125, 8.0);
            const double totalFrames = static_cast<double>(clip.samples.size() / clip.channels);
            const float gain = Clamp01(voice.options.volume) * Clamp01(settings.masterVolume) *
                Clamp01(BusVolume(voice.options.bus));
            float spatialGain = 1.0f, pan = 0.0f;
            if (voice.options.spatial) {
                const float dx = voice.options.position.x - listener.x;
                const float dy = voice.options.position.y - listener.y;
                const float dz = voice.options.position.z - listener.z;
                const float distance = std::sqrt(dx*dx + dy*dy + dz*dz);
                const float maxD = std::max(voice.options.maxDistance, voice.options.minDistance + 0.001f);
                const float attenuation = 1.0f - Clamp01((distance - voice.options.minDistance) /
                                                          (maxD - voice.options.minDistance));
                spatialGain = attenuation;
                const float rightX = forward.y * up.z - forward.z * up.y;
                const float rightY = forward.z * up.x - forward.x * up.z;
                const float rightZ = forward.x * up.y - forward.y * up.x;
                const float rightLength = std::max(0.0001f, std::sqrt(rightX*rightX + rightY*rightY + rightZ*rightZ));
                pan = std::clamp((dx*rightX + dy*rightY + dz*rightZ) /
                                 (rightLength * std::max(distance, 0.0001f)), -1.0f, 1.0f);
            }
            const float leftGain = gain * spatialGain * (pan > 0 ? 1.0f - pan : 1.0f);
            const float rightGain = gain * spatialGain * (pan < 0 ? 1.0f + pan : 1.0f);
            for (std::size_t frame = 0; frame < frames; ++frame) {
                if (voice.cursor >= totalFrames) {
                    if (voice.options.loop && totalFrames > 0) voice.cursor = std::fmod(voice.cursor, totalFrames);
                    else break;
                }
                const auto sourceFrame = static_cast<std::size_t>(voice.cursor);
                const auto nextFrame = std::min(sourceFrame + 1, static_cast<std::size_t>(totalFrames - 1));
                const float frac = static_cast<float>(voice.cursor - sourceFrame);
                for (std::uint16_t ch = 0; ch < outChannels; ++ch) {
                    const std::uint16_t srcCh = clip.channels == 1 ? 0 :
                        std::min<std::uint16_t>(ch, static_cast<std::uint16_t>(clip.channels - 1));
                    const float a = clip.samples[sourceFrame * clip.channels + srcCh];
                    const float b = clip.samples[nextFrame * clip.channels + srcCh];
                    const float sample = a + (b - a) * frac;
                    output[frame * outChannels + ch] += sample *
                        (outChannels > 1 && ch == 0 ? leftGain : (outChannels > 1 && ch == 1 ? rightGain : gain * spatialGain));
                }
                voice.cursor += step;
            }
            if (voice.cursor >= totalFrames && !voice.options.loop) it = voices.erase(it);
            else ++it;
        }
        const std::size_t samples = frames * outChannels;
        for (std::size_t i = 0; i < samples; ++i)
            output[i] = std::clamp(output[i], -1.0f, 1.0f);
    }

#ifdef _WIN32
    void RunWasapi() {
        while (!stopping.load(std::memory_order_acquire)) {
            const DWORD wait = WaitForSingleObject(audioEvent, 100);
            if (wait != WAIT_OBJECT_0) continue;
            UINT32 padding = 0;
            if (FAILED(audioClient->GetCurrentPadding(&padding))) continue;
            if (padding >= bufferFrames) continue;
            const UINT32 frames = bufferFrames - padding;
            if (!frames) continue;
            BYTE* bytes = nullptr;
            if (FAILED(renderClient->GetBuffer(frames, &bytes))) continue;
            const auto channels = mixFormat->nChannels;
            std::vector<float> mix(static_cast<std::size_t>(frames) * channels);
            Mix(mix.data(), frames, channels);
            if (outputFloat) {
                std::memcpy(bytes, mix.data(), mix.size() * sizeof(float));
            } else if (mixFormat->wBitsPerSample == 16) {
                auto* out = reinterpret_cast<std::int16_t*>(bytes);
                for (std::size_t i=0; i<mix.size(); ++i)
                    out[i] = static_cast<std::int16_t>(mix[i] * 32767.0f);
            } else if (mixFormat->wBitsPerSample == 32) {
                auto* out = reinterpret_cast<std::int32_t*>(bytes);
                for (std::size_t i=0; i<mix.size(); ++i)
                    out[i] = static_cast<std::int32_t>(mix[i] * 2147483647.0f);
            } else if (mixFormat->wBitsPerSample == 24) {
                for (std::size_t i=0; i<mix.size(); ++i) {
                    const auto sample = static_cast<std::int32_t>(std::lround(mix[i] * 8388607.0f));
                    bytes[i*3] = static_cast<BYTE>(sample & 0xff);
                    bytes[i*3+1] = static_cast<BYTE>((sample >> 8) & 0xff);
                    bytes[i*3+2] = static_cast<BYTE>((sample >> 16) & 0xff);
                }
            } else if (mixFormat->wBitsPerSample == 8) {
                for (std::size_t i=0; i<mix.size(); ++i)
                    bytes[i] = static_cast<BYTE>(std::clamp(std::lround(mix[i] * 127.5f + 128.0f), 0l, 255l));
            } else {
                std::memset(bytes, 0, mix.size() * mixFormat->wBitsPerSample / 8);
            }
            renderClient->ReleaseBuffer(frames, 0);
        }
    }
#endif
};

AudioEngine::AudioEngine() : impl_(std::make_unique<Impl>()) {}
AudioEngine::~AudioEngine() { Shutdown(); }
AudioEngine::AudioEngine(AudioEngine&&) noexcept = default;
AudioEngine& AudioEngine::operator=(AudioEngine&&) noexcept = default;

bool AudioEngine::Initialize(const AudioSettings& settings) {
    if (!impl_ || impl_->initialized || settings.sampleRate < 8000 ||
        settings.sampleRate > 192000 || (settings.channels != 1 && settings.channels != 2)) return false;
    impl_->settings = settings;
    impl_->settings.masterVolume = Clamp01(settings.masterVolume);
    impl_->settings.sfxVolume = Clamp01(settings.sfxVolume);
    impl_->settings.musicVolume = Clamp01(settings.musicVolume);
    impl_->busVolumes = {impl_->settings.sfxVolume, impl_->settings.musicVolume, 0.8f, 1.0f};
#ifdef _WIN32
    using Microsoft::WRL::ComPtr;
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool uninitializeCom = SUCCEEDED(hr);
    if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) return false;
    ComPtr<IMMDeviceEnumerator> enumerator;
    ComPtr<IMMDevice> device;
    hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                          IID_PPV_ARGS(&enumerator));
    if (SUCCEEDED(hr)) hr = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device);
    if (SUCCEEDED(hr)) hr = device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
                                            reinterpret_cast<void**>(impl_->audioClient.GetAddressOf()));
    if (SUCCEEDED(hr)) hr = impl_->audioClient->GetMixFormat(&impl_->mixFormat);
    if (SUCCEEDED(hr)) {
        impl_->settings.sampleRate = impl_->mixFormat->nSamplesPerSec;
        impl_->settings.channels = impl_->mixFormat->nChannels;
        impl_->outputFloat = impl_->mixFormat->wFormatTag == WAVE_FORMAT_IEEE_FLOAT;
        if (impl_->mixFormat->wFormatTag == WAVE_FORMAT_EXTENSIBLE &&
            impl_->mixFormat->cbSize >= sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX)) {
            const auto* extensible = reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(impl_->mixFormat);
            impl_->outputFloat = IsEqualGUID(extensible->SubFormat, KSDATAFORMAT_SUBTYPE_IEEE_FLOAT) != FALSE;
        }
    }
    if (SUCCEEDED(hr)) {
        REFERENCE_TIME duration = 1000000;
        hr = impl_->audioClient->Initialize(AUDCLNT_SHAREMODE_SHARED,
            AUDCLNT_STREAMFLAGS_EVENTCALLBACK, duration, 0, impl_->mixFormat, nullptr);
    }
    if (SUCCEEDED(hr)) {
        impl_->audioEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!impl_->audioEvent) hr = E_FAIL;
    }
    if (SUCCEEDED(hr)) hr = impl_->audioClient->SetEventHandle(impl_->audioEvent);
    if (SUCCEEDED(hr)) hr = impl_->audioClient->GetBufferSize(&impl_->bufferFrames);
    if (SUCCEEDED(hr)) hr = impl_->audioClient->GetService(IID_PPV_ARGS(&impl_->renderClient));
    if (SUCCEEDED(hr)) hr = impl_->audioClient->Start();
    if (FAILED(hr)) {
        if (impl_->audioEvent) CloseHandle(impl_->audioEvent);
        impl_->audioEvent = nullptr;
        if (impl_->mixFormat) CoTaskMemFree(impl_->mixFormat);
        impl_->mixFormat = nullptr;
        impl_->renderClient.Reset(); impl_->audioClient.Reset();
        if (uninitializeCom) CoUninitialize();
        return false;
    }
    impl_->comInitialized = uninitializeCom;
    impl_->stopping.store(false, std::memory_order_release);
    impl_->mixer = std::thread([p=impl_.get()] { p->RunWasapi(); });
    impl_->initialized = true;
    return true;
#else
    return false; // no native output backend on this platform in the first implementation
#endif
}

void AudioEngine::Shutdown() noexcept {
    if (!impl_ || !impl_->initialized) return;
#ifdef _WIN32
    impl_->stopping.store(true, std::memory_order_release);
    if (impl_->audioEvent) SetEvent(impl_->audioEvent);
    if (impl_->mixer.joinable()) impl_->mixer.join();
    impl_->audioClient->Stop();
    if (impl_->audioEvent) CloseHandle(impl_->audioEvent);
    impl_->audioEvent = nullptr;
    if (impl_->mixFormat) CoTaskMemFree(impl_->mixFormat);
    impl_->mixFormat = nullptr;
    impl_->renderClient.Reset(); impl_->audioClient.Reset();
    if (impl_->comInitialized) CoUninitialize();
    impl_->comInitialized = false;
#endif
    std::lock_guard lock(impl_->mutex);
    impl_->voices.clear(); impl_->clips.clear();
    impl_->initialized = false;
}

bool AudioEngine::IsInitialized() const noexcept { return impl_ && impl_->initialized; }

bool AudioEngine::LoadSound(const std::string& id, const std::string& path) {
    if (!impl_ || !impl_->initialized || id.empty() || path.empty()) return false;
    auto clip = std::make_shared<Clip>();
    bool loaded = false;
    const auto dot = path.find_last_of('.');
    std::string ext = dot == std::string::npos ? std::string{} : path.substr(dot);
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c){ return static_cast<char>(std::tolower(c)); });
#ifdef XWE_HAS_VORBISFILE
    if (ext == ".ogg") loaded = LoadOggVorbis(path, *clip);
#endif
    if (!loaded && ext != ".ogg") loaded = LoadWavPcm(path, *clip);
    if (!loaded) return false;
    std::lock_guard lock(impl_->mutex);
    impl_->clips[id] = std::move(clip);
    return true;
}
void AudioEngine::UnloadSound(const std::string& id) noexcept {
    if (!impl_) return;
    std::lock_guard lock(impl_->mutex);
    impl_->clips.erase(id);
}
AudioHandle AudioEngine::Play(const std::string& id, const SoundOptions& options) {
    if (!impl_ || !impl_->initialized) return InvalidAudioHandle;
    std::lock_guard lock(impl_->mutex);
    const auto found = impl_->clips.find(id);
    if (found == impl_->clips.end()) return InvalidAudioHandle;
    auto handle = impl_->nextHandle.fetch_add(1);
    if (handle == InvalidAudioHandle) handle = impl_->nextHandle.fetch_add(1);
    auto safe = options;
    safe.volume = Clamp01(safe.volume);
    safe.pitch = std::isfinite(safe.pitch) ? std::clamp(safe.pitch, 0.125f, 8.0f) : 1.0f;
    safe.minDistance = std::isfinite(safe.minDistance) ? std::max(0.0f, safe.minDistance) : 1.0f;
    safe.maxDistance = std::isfinite(safe.maxDistance) ? std::max(safe.minDistance + 0.001f, safe.maxDistance) : 100.0f;
    impl_->voices.push_back({handle, found->second, safe});
    return handle;
}
void AudioEngine::Stop(AudioHandle handle) noexcept {
    if (!impl_) return;
    std::lock_guard lock(impl_->mutex);
    std::erase_if(impl_->voices, [handle](const Impl::Voice& v){ return v.handle == handle; });
}
void AudioEngine::StopAll() noexcept {
    if (!impl_) return;
    std::lock_guard lock(impl_->mutex);
    impl_->voices.clear();
}
void AudioEngine::SetPaused(AudioHandle handle, bool paused) noexcept {
    if (!impl_) return;
    std::lock_guard lock(impl_->mutex);
    for (auto& v : impl_->voices) if (v.handle == handle) v.paused = paused;
}
void AudioEngine::SetVolume(AudioHandle handle, float volume) noexcept {
    if (!impl_) return;
    std::lock_guard lock(impl_->mutex);
    for (auto& v : impl_->voices) if (v.handle == handle) v.options.volume = Clamp01(volume);
}
void AudioEngine::SetBusVolume(AudioBus bus, float volume) noexcept {
    if (!impl_) return;
    std::lock_guard lock(impl_->mutex);
    const auto index = static_cast<std::size_t>(bus);
    if (index < impl_->busVolumes.size()) impl_->busVolumes[index] = Clamp01(volume);
}
void AudioEngine::SetMasterVolume(float volume) noexcept {
    if (!impl_) return;
    std::lock_guard lock(impl_->mutex);
    impl_->settings.masterVolume = Clamp01(volume);
}
void AudioEngine::SetListener(const Vec3& position, const Vec3& forward, const Vec3& up) noexcept {
    if (!impl_) return;
    std::lock_guard lock(impl_->mutex);
    impl_->listener = position; impl_->forward = forward; impl_->up = up;
}
bool AudioEngine::IsPlaying(AudioHandle handle) const noexcept {
    if (!impl_) return false;
    std::lock_guard lock(impl_->mutex);
    return std::any_of(impl_->voices.begin(), impl_->voices.end(),
                       [handle](const Impl::Voice& v){ return v.handle == handle; });
}
} // namespace XWe::Audio

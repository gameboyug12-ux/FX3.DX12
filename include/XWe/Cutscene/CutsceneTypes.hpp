#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
namespace XWe::Cutscene {
enum class Backend : uint32_t { DX11=11, DX12=12 };
enum class PixelFormat : uint32_t { RGBA8 };
struct VideoFrame { const uint8_t* data=nullptr;uint32_t width=0,height=0,stride=0;PixelFormat format=PixelFormat::RGBA8;double pts_seconds=0; };
struct AudioChunk { const float* samples=nullptr;uint32_t frames=0,channels=2;uint32_t sample_rate=48000;double pts_seconds=0; };
struct MediaInfo { uint32_t width=0,height=0;double duration_seconds=0;uint32_t video_fps_num=0,video_fps_den=1;uint32_t audio_sample_rate=0,audio_channels=0;bool has_video=false,has_audio=false; };
class IMediaDecoder {
public: virtual ~IMediaDecoder()=default;
 virtual bool Open(const std::wstring& path,MediaInfo& info,std::wstring& error)=0;
 virtual bool DecodeVideo(VideoFrame& frame)=0;
 virtual bool DecodeAudio(AudioChunk& chunk)=0;
 virtual bool Seek(double seconds)=0;
 virtual void Close() noexcept=0;
};
class IAudioOutput {
public: virtual ~IAudioOutput()=default;
 virtual bool Initialize(uint32_t sample_rate,uint32_t channels)=0;
 virtual bool Submit(const AudioChunk& chunk)=0;
 virtual void Pause(bool paused)=0;
 virtual void Flush()=0;
 virtual void Shutdown() noexcept=0;
};
struct PlayerOptions { bool loop=false;bool audio_enabled=true;bool subtitles_enabled=true;double playback_rate=1.0; };
enum class State:uint32_t { Stopped,Playing,Paused,Ended,Error };
}

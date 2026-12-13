#pragma once
// Stable XWe Engine SDK companion header for native static-library consumers.
// Public datatypes are deliberately POD/standard-library friendly and do not
// expose private engine implementation classes.

#include <cstdint>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>
#include <optional>
#include <memory>
#include <functional>

#if defined(_WIN32)
  #if defined(XWE_SDK_SHARED)
    #if defined(XWE_SDK_BUILD)
      #define XWE_SDK_API __declspec(dllexport)
    #else
      #define XWE_SDK_API __declspec(dllimport)
    #endif
  #else
    #define XWE_SDK_API
  #endif
#else
  #if defined(XWE_SDK_SHARED) && defined(XWE_SDK_BUILD)
    #define XWE_SDK_API __attribute__((visibility("default")))
  #else
    #define XWE_SDK_API
  #endif
#endif

namespace XWe::SDK {
inline constexpr std::uint32_t ABI_VERSION_MAJOR = 1;
inline constexpr std::uint32_t ABI_VERSION_MINOR = 0;
inline constexpr std::uint32_t ABI_VERSION = (ABI_VERSION_MAJOR << 16) | ABI_VERSION_MINOR;

using EntityId = std::uint64_t;
using ResourceId = std::uint64_t;
using Tick = std::uint64_t;
using Nanoseconds = std::uint64_t;

struct Version { std::uint32_t major{}, minor{}, patch{}, build{}; };
struct Vec2 { float x{}, y{}; };
struct Vec3 { float x{}, y{}, z{}; };
struct Vec4 { float x{}, y{}, z{}, w{}; };
struct Quaternion { float x{}, y{}, z{}, w{1.0f}; };
struct Matrix4x4 { float m[16]{}; };
struct Transform { Vec3 position{}; Quaternion rotation{}; Vec3 scale{1.0f,1.0f,1.0f}; };
struct Bounds { Vec3 min{}; Vec3 max{}; };
struct ColorRGBA8 { std::uint8_t r{}, g{}, b{}, a{255}; };
struct Handle { std::uint32_t index{0xffffffffu}; std::uint32_t generation{}; };
struct EntityHandle : Handle {};
struct AssetHandle : Handle {};
struct BufferHandle : Handle {};
struct TextureHandle : Handle {};
struct PipelineHandle : Handle {};

enum class Result : std::int32_t {
    Ok=0, InvalidArgument=1, NotInitialized=2, NotFound=3, Unsupported=4,
    OutOfMemory=5, IoError=6, CompileError=7, RuntimeError=8, Busy=9,
    Cancelled=10, InternalError=0x7fffffff
};
enum class LogLevel : std::uint8_t { Trace, Debug, Info, Warning, Error, Critical };
enum class Platform : std::uint8_t { Unknown, Windows, Linux, macOS, Xbox, PlayStation };
enum class Renderer : std::uint8_t { Null, D3D12, Vulkan, Metal, WebGPU };
enum class AssetState : std::uint8_t { Unloaded, Queued, Loading, Ready, Failed };

struct StringView { const char* data{}; std::size_t size{}; };
struct ByteView { const std::byte* data{}; std::size_t size{}; };
struct MutableByteView { std::byte* data{}; std::size_t size{}; };
struct EngineInfo { Version version{}; Platform platform{}; Renderer renderer{}; StringView buildName{}; };
struct FrameInfo { Tick tick{}; float deltaSeconds{}; float elapsedSeconds{}; std::uint32_t frameIndex{}; };
struct AssetInfo { AssetHandle handle{}; AssetState state{}; std::uint64_t byteSize{}; StringView path{}; };
struct NativeFunctionDesc { StringView name{}; StringView signature{}; StringView description{}; };

using LogCallback = void(*)(LogLevel, StringView message, void* userData);
using TickCallback = void(*)(const FrameInfo*, void* userData);

} // namespace XWe::SDK

// Optional component-specific companion headers.
#if __has_include("XWe/EngineSDK.hpp")
  #include "XWe/EngineSDK.hpp"
#endif
#if __has_include("XWe/Scripting/LuaMissionSDK.hpp")
  #include "XWe/Scripting/LuaMissionSDK.hpp"
#endif
#if __has_include("XWe/Scripting/LuaMissionABI.h")
  #include "XWe/Scripting/LuaMissionABI.h"
#endif

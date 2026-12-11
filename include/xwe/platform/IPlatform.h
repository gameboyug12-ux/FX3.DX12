#pragma once
#include <cstdint>
#include <string>

namespace xwe::platform {
enum class OSFamily { Windows, Linux, MacOS, Unknown };
struct OSInfo {
    OSFamily family = OSFamily::Unknown;
    std::string name;
    std::string version;
    std::uint32_t logicalCpuCount = 0;
};
class IPlatform {
public:
    virtual ~IPlatform() = default;
    virtual OSInfo GetOSInfo() const = 0;
    virtual std::uint64_t GetMonotonicTimeNs() const = 0;
    virtual void SleepForMs(std::uint32_t milliseconds) const = 0;
};
class NativePlatform final : public IPlatform {
public:
    OSInfo GetOSInfo() const override;
    std::uint64_t GetMonotonicTimeNs() const override;
    void SleepForMs(std::uint32_t milliseconds) const override;
};
}

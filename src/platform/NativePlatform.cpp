#include "xwe/platform/IPlatform.h"
#include <chrono>
#include <thread>

#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#elif defined(__APPLE__)
#include <TargetConditionals.h>
#endif

namespace xwe::platform {
OSInfo NativePlatform::GetOSInfo() const {
    OSInfo info;
    info.logicalCpuCount = std::thread::hardware_concurrency();
#if defined(_WIN32)
    info.family = OSFamily::Windows; info.name = "Windows";
#elif defined(__APPLE__)
    info.family = OSFamily::MacOS; info.name = "macOS";
#elif defined(__linux__)
    info.family = OSFamily::Linux; info.name = "Linux";
#else
    info.family = OSFamily::Unknown; info.name = "Unknown";
#endif
    return info;
}
std::uint64_t NativePlatform::GetMonotonicTimeNs() const {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}
void NativePlatform::SleepForMs(std::uint32_t milliseconds) const {
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}
}

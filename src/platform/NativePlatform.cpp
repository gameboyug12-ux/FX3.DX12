#include "xwe/platform/IPlatform.h"
#include "XWe/HAL.h"
namespace xwe::platform {
OSInfo NativePlatform::GetOSInfo() const {
    OSInfo info;
    XWeHALSystemInfo native{}; native.struct_size=sizeof(native);
    if(XWeHALGetSystemInfo(&native)) {
        switch(native.platform) {
        case XWE_HAL_PLATFORM_WINDOWS: info.family=OSFamily::Windows; break;
        case XWE_HAL_PLATFORM_LINUX: info.family=OSFamily::Linux; break;
        case XWE_HAL_PLATFORM_MACOS: info.family=OSFamily::MacOS; break;
        default: info.family=OSFamily::Unknown; break;
        }
        info.name=native.platform_name;
        info.logicalCpuCount=native.logical_cpu_count;
    }
    return info;
}
std::uint64_t NativePlatform::GetMonotonicTimeNs() const { return XWeHALMonotonicTimeNs(); }
void NativePlatform::SleepForMs(std::uint32_t milliseconds) const { XWeHALSleepMs(milliseconds); }
}

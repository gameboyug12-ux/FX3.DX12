#pragma once
#include <stdint.h>
#ifdef _WIN32
# if defined(XWE_HAL_BUILD)
#  define XWE_HAL_API __declspec(dllexport)
# else
#  define XWE_HAL_API __declspec(dllimport)
# endif
#else
# define XWE_HAL_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define XWE_HAL_ABI_VERSION 2u
#define XWE_HAL_CAP_GDK 0x00000001u
#define XWE_HAL_CAP_D3D12 0x00000002u
#define XWE_HAL_CAP_DESKTOP_WINDOW 0x00000004u
typedef enum XWeHALPlatform { XWE_HAL_PLATFORM_UNKNOWN=0, XWE_HAL_PLATFORM_WINDOWS=1, XWE_HAL_PLATFORM_LINUX=2, XWE_HAL_PLATFORM_MACOS=3 } XWeHALPlatform;
typedef struct XWeHALCapabilities { uint32_t struct_size; uint32_t abi_version; uint32_t capability_flags; uint32_t gdk_version; uint32_t platform_family; uint32_t reserved; } XWeHALCapabilities;
typedef struct XWeHALSystemInfo { uint32_t struct_size; uint32_t abi_version; XWeHALPlatform platform; uint32_t logical_cpu_count; uint64_t page_size; char platform_name[32]; } XWeHALSystemInfo;
XWE_HAL_API uint32_t XWeHALGetAbiVersion(void);
XWE_HAL_API int32_t XWeHALGetCapabilities(XWeHALCapabilities* out_caps);
XWE_HAL_API int32_t XWeHALGetSystemInfo(XWeHALSystemInfo* out_info);
XWE_HAL_API uint64_t XWeHALMonotonicTimeNs(void);
XWE_HAL_API void XWeHALSleepMs(uint32_t milliseconds);
/* UTF-8 path/name; module lifetime must outlive all calls into its exports. */
XWE_HAL_API void* XWeHALLoadModule(const char* utf8_path);
XWE_HAL_API void* XWeHALGetSymbol(void* module, const char* symbol_name);
XWE_HAL_API void XWeHALUnloadModule(void* module);
XWE_HAL_API int32_t XWeHALFileExists(const char* utf8_path);
#ifdef __cplusplus
}
#endif

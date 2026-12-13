#pragma once
#include <stdint.h>
#if defined(_WIN32)
# if defined(XWE_GDK_PLATFORM_BUILD)
#  define XWE_GDK_PLATFORM_API __declspec(dllexport)
# else
#  define XWE_GDK_PLATFORM_API __declspec(dllimport)
# endif
#else
# define XWE_GDK_PLATFORM_API
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define XWE_GDK_PLATFORM_ABI_VERSION 1u
/* Initializes Xbox Game Runtime and platform services once for the process.
   Returns 1 on success, 0 on failure; safe to call repeatedly after success. */
XWE_GDK_PLATFORM_API int32_t XWeGDKPlatformInitialize(void);
/* Releases initialized GDK runtime/platform services. Call after all engine systems stop. */
XWE_GDK_PLATFORM_API void XWeGDKPlatformShutdown(void);
/* Returns the ABI version implemented by this module. */
XWE_GDK_PLATFORM_API uint32_t XWeGDKPlatformGetAbiVersion(void);
#ifdef __cplusplus
}
#endif

#include "XWe/GDKPlatform.h"
#if !defined(_WIN32) || !defined(XWE_GDK_ENABLED)
#error "XWe GDK platform module must be built for Windows with XWE_GDK_ENABLED"
#endif
#include <XGameRuntime.h>
#include <XGamePlatform.h>
#include <mutex>
namespace { std::mutex g_mutex; bool g_initialized=false; }
extern "C" XWE_GDK_PLATFORM_API uint32_t XWeGDKPlatformGetAbiVersion(void) { return XWE_GDK_PLATFORM_ABI_VERSION; }
extern "C" XWE_GDK_PLATFORM_API int32_t XWeGDKPlatformInitialize(void) {
 std::lock_guard<std::mutex> lock(g_mutex);
 if(g_initialized) return 1;
 HRESULT hr=XGameRuntimeInitialize();
 if(FAILED(hr)) return 0;
 hr=XGamePlatformInitialize();
 if(FAILED(hr)){ XGameRuntimeUninitialize(); return 0; }
 g_initialized=true; return 1;
}
extern "C" XWE_GDK_PLATFORM_API void XWeGDKPlatformShutdown(void) {
 std::lock_guard<std::mutex> lock(g_mutex);
 if(!g_initialized) return;
 XGamePlatformUninitialize();
 XGameRuntimeUninitialize();
 g_initialized=false;
}

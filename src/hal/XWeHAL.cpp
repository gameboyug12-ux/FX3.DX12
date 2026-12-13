#include "XWe/HAL.h"
#include <cerrno>
#include <time.h>
#include <string>
#include <cstring>
#if defined(_WIN32)
# define NOMINMAX
# include <windows.h>
# include <filesystem>
#elif defined(__APPLE__)
# include <dlfcn.h>
# include <unistd.h>
# include <sys/stat.h>
# include <sys/types.h>
# include <sys/sysctl.h>
#else
# include <dlfcn.h>
# include <unistd.h>
# include <sys/stat.h>
#endif
extern "C" XWE_HAL_API uint32_t XWeHALGetAbiVersion(void) { return XWE_HAL_ABI_VERSION; }
extern "C" XWE_HAL_API int32_t XWeHALGetCapabilities(XWeHALCapabilities* out) {
 if (!out || out->struct_size < sizeof(XWeHALCapabilities)) return 0;
 XWeHALCapabilities c{}; c.struct_size=sizeof(c); c.abi_version=XWE_HAL_ABI_VERSION;
#if defined(_WIN32)
 c.capability_flags=XWE_HAL_CAP_D3D12|XWE_HAL_CAP_DESKTOP_WINDOW; c.platform_family=1u;
# if defined(XWE_GDK_ENABLED)
 c.capability_flags|=XWE_HAL_CAP_GDK; c.gdk_version=XWE_GDK_VERSION; c.platform_family=2u;
# endif
#elif defined(__APPLE__)
 c.platform_family=3u;
#else
 c.platform_family=4u;
#endif
 *out=c; return 1;
}

extern "C" XWE_HAL_API int32_t XWeHALGetSystemInfo(XWeHALSystemInfo* out) {
 if (!out || out->struct_size < sizeof(XWeHALSystemInfo)) return 0;
 XWeHALSystemInfo v{}; v.struct_size=sizeof(v); v.abi_version=XWE_HAL_ABI_VERSION;
#if defined(_WIN32)
 SYSTEM_INFO si{}; GetSystemInfo(&si); v.platform=XWE_HAL_PLATFORM_WINDOWS; v.logical_cpu_count=si.dwNumberOfProcessors; v.page_size=si.dwPageSize; std::strncpy(v.platform_name,"Windows",sizeof(v.platform_name)-1);
#elif defined(__APPLE__)
 v.platform=XWE_HAL_PLATFORM_MACOS; v.logical_cpu_count=static_cast<uint32_t>(::sysconf(_SC_NPROCESSORS_ONLN)); v.page_size=static_cast<uint64_t>(::getpagesize()); std::strncpy(v.platform_name,"macOS",sizeof(v.platform_name)-1);
#else
 v.platform=XWE_HAL_PLATFORM_LINUX; v.logical_cpu_count=static_cast<uint32_t>(::sysconf(_SC_NPROCESSORS_ONLN)); v.page_size=static_cast<uint64_t>(::sysconf(_SC_PAGESIZE)); std::strncpy(v.platform_name,"Linux",sizeof(v.platform_name)-1);
#endif
 *out=v; return 1;
}
extern "C" XWE_HAL_API uint64_t XWeHALMonotonicTimeNs(void) {
#if defined(_WIN32)
 LARGE_INTEGER counter{},frequency{}; if(!QueryPerformanceCounter(&counter)||!QueryPerformanceFrequency(&frequency)||frequency.QuadPart<=0)return 0;
 const uint64_t ticks=static_cast<uint64_t>(counter.QuadPart),hz=static_cast<uint64_t>(frequency.QuadPart);
 return (ticks/hz)*1000000000ull+((ticks%hz)*1000000000ull)/hz;
#else
 struct timespec ts{}; if(::clock_gettime(CLOCK_MONOTONIC,&ts)!=0)return 0;
 return static_cast<uint64_t>(ts.tv_sec)*1000000000ull+static_cast<uint64_t>(ts.tv_nsec);
#endif
}
extern "C" XWE_HAL_API void XWeHALSleepMs(uint32_t ms) {
#if defined(_WIN32)
 ::Sleep(ms);
#else
 struct timespec req{static_cast<time_t>(ms/1000),static_cast<long>((ms%1000)*1000000u)},rem{};
 while(::nanosleep(&req,&rem)!=0&&errno==EINTR)req=rem;
#endif
}
extern "C" XWE_HAL_API void* XWeHALLoadModule(const char* path) {
 if (!path || !*path) return nullptr;
#if defined(_WIN32)
 int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path,-1,nullptr,0); if(n<=0) return nullptr; std::wstring w(static_cast<size_t>(n),L'\\0'); if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path,-1,w.data(),n)) return nullptr; return reinterpret_cast<void*>(LoadLibraryW(w.c_str()));
#else
 return dlopen(path,RTLD_NOW|RTLD_LOCAL);
#endif
}
extern "C" XWE_HAL_API void* XWeHALGetSymbol(void* module,const char* name) { if(!module||!name)return nullptr;
#if defined(_WIN32)
 return reinterpret_cast<void*>(GetProcAddress(reinterpret_cast<HMODULE>(module),name));
#else
 return dlsym(module,name);
#endif
}
extern "C" XWE_HAL_API void XWeHALUnloadModule(void* module) { if(!module)return;
#if defined(_WIN32)
 FreeLibrary(reinterpret_cast<HMODULE>(module));
#else
 dlclose(module);
#endif
}
extern "C" XWE_HAL_API int32_t XWeHALFileExists(const char* path) { if(!path||!*path)return 0;
#if defined(_WIN32)
 int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path,-1,nullptr,0); if(n<=0)return 0; std::wstring w(static_cast<size_t>(n),L'\\0'); if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path,-1,w.data(),n))return 0; DWORD a=GetFileAttributesW(w.c_str()); return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_DIRECTORY);
#else
 struct stat st{}; return ::stat(path,&st)==0 && S_ISREG(st.st_mode);
#endif
}

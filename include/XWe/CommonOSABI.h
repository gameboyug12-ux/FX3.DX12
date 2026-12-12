#pragma once
#include <stdint.h>
#include <stddef.h>
#if defined(_WIN32)
# if defined(XWE_OS_ABI_BUILD)
#  define XWE_OS_ABI_API __declspec(dllexport)
# else
#  define XWE_OS_ABI_API __declspec(dllimport)
# endif
#else
# define XWE_OS_ABI_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define XWE_OS_ABI_VERSION 1u
typedef struct XWeOSApi {
 uint32_t struct_size, abi_version;
 void* (*allocate)(size_t size,size_t alignment);
 void (*deallocate)(void* ptr,size_t alignment);
 uint64_t (*monotonic_time_ns)(void);
 void (*sleep_ms)(uint32_t milliseconds);
 int32_t (*file_exists_utf8)(const char* path);
 void* (*load_module_utf8)(const char* path);
 void* (*get_symbol)(void* module,const char* symbol);
 void (*unload_module)(void* module);
 uint32_t (*logical_cpu_count)(void);
 uint64_t (*page_size)(void);
} XWeOSApi;
/* Stable C ABI table; platform implementation is selected at build/port time. */
XWE_OS_ABI_API uint32_t XWeOSGetAbiVersion(void);
XWE_OS_ABI_API int32_t XWeOSGetApi(uint32_t requested_version,XWeOSApi* out_api);
#ifdef __cplusplus
}
#endif

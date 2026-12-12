#pragma once
/* Stable, C-compatible plugin ABI. Do not expose STL, exceptions, or compiler-owned
   objects across this boundary. Strings are UTF-8 and structs are size-versioned. */
#include <stdint.h>
#include <stddef.h>
#if defined(_WIN32)
# define XWE_ABI_CALL __cdecl
# if defined(XWE_MODULE_BUILD)
#  define XWE_ABI_EXPORT __declspec(dllexport)
# else
#  define XWE_ABI_EXPORT
# endif
#else
# define XWE_ABI_CALL
# define XWE_ABI_EXPORT __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define XWE_ABI_VERSION 1u
#define XWE_ABI_ENTRYPOINT "XWeGetModuleABI"
typedef struct XWeAbiHost {
    uint32_t struct_size;
    uint32_t abi_version;
    void* host_context;
    void* (XWE_ABI_CALL *query_service)(void* host_context, const char* service_id_utf8);
    int32_t (XWE_ABI_CALL *register_service)(void* host_context, const char* service_id_utf8, void* service);
    void (XWE_ABI_CALL *unregister_service)(void* host_context, const char* service_id_utf8, void* service);
} XWeAbiHost;
typedef struct XWeAbiModule {
    uint32_t struct_size;
    uint32_t abi_version;
    const char* name_utf8;
    const char* version_utf8;
    const char* build_id_utf8;
    void* module_context;
    int32_t (XWE_ABI_CALL *initialize)(void* module_context, const XWeAbiHost* host, char* error_utf8, size_t error_capacity);
    void (XWE_ABI_CALL *shutdown)(void* module_context);
    void (XWE_ABI_CALL *destroy)(void* module_context);
} XWeAbiModule;
typedef const XWeAbiModule* (XWE_ABI_CALL *XWeGetModuleABIFn)(void);
#ifdef __cplusplus
}
#endif

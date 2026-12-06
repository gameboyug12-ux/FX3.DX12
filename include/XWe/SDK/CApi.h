#pragma once

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
#  if defined(XWE_SDK_BUILD)
#    define XWE_C_API __declspec(dllexport)
#  else
#    define XWE_C_API __declspec(dllimport)
#  endif
#  define XWE_C_CALL __cdecl
#else
#  define XWE_C_API
#  define XWE_C_CALL
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct XweSdkHandle XweSdkHandle;

typedef enum XweSdkStatus {
    XWE_SDK_STATUS_OK = 0,
    XWE_SDK_STATUS_INVALID_ARGUMENT = 1,
    XWE_SDK_STATUS_NOT_FOUND = 2,
    XWE_SDK_STATUS_INCOMPATIBLE_ABI = 3,
    XWE_SDK_STATUS_MODULE_FAILURE = 4,
    XWE_SDK_STATUS_INTERNAL_ERROR = 5
} XweSdkStatus;

XWE_C_API uint32_t XWE_C_CALL xwe_sdk_get_abi_version(void);
XWE_C_API XweSdkHandle* XWE_C_CALL xwe_sdk_create(void);
XWE_C_API void XWE_C_CALL xwe_sdk_destroy(XweSdkHandle* handle);

/* All strings are UTF-8. Error output is optional; capacity includes NUL. */
XWE_C_API XweSdkStatus XWE_C_CALL xwe_sdk_load_module(
    XweSdkHandle* handle, const char* utf8_path, char* error_utf8, size_t error_capacity);
XWE_C_API XweSdkStatus XWE_C_CALL xwe_sdk_unload_module(
    XweSdkHandle* handle, const char* utf8_module_name, char* error_utf8, size_t error_capacity);
XWE_C_API void XWE_C_CALL xwe_sdk_unload_all(XweSdkHandle* handle);
XWE_C_API size_t XWE_C_CALL xwe_sdk_loaded_module_count(XweSdkHandle* handle);
/* Returns required bytes including NUL. If buffer/capacity are supplied, copies truncated UTF-8 safely. */
XWE_C_API size_t XWE_C_CALL xwe_sdk_get_loaded_module_name(
    XweSdkHandle* handle, size_t index, char* buffer, size_t capacity);

/* Opaque service pointers are borrowed. Their lifetime is owned by the provider. */
XWE_C_API void* XWE_C_CALL xwe_sdk_query_service(XweSdkHandle* handle, const char* utf8_service_id);
XWE_C_API XweSdkStatus XWE_C_CALL xwe_sdk_register_service(
    XweSdkHandle* handle, const char* utf8_service_id, void* service);
XWE_C_API void XWE_C_CALL xwe_sdk_unregister_service(
    XweSdkHandle* handle, const char* utf8_service_id, void* service);

#ifdef __cplusplus
}
#endif

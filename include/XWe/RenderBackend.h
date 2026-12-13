#pragma once

#include <stdint.h>

#if defined(XWE_RENDER_STATIC)
#  define XWE_RENDER_API
#elif defined(_WIN32)
#  if defined(XWE_RENDER_BUILD)
#    define XWE_RENDER_API __declspec(dllexport)
#  else
#    define XWE_RENDER_API __declspec(dllimport)
#  endif
#else
#  define XWE_RENDER_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum XWeRenderBackendKind {
    XWE_RENDER_BACKEND_UNKNOWN = 0,
    XWE_RENDER_BACKEND_D3D12 = 1,
    XWE_RENDER_BACKEND_VULKAN = 2,
    XWE_RENDER_BACKEND_WEBGPU = 3,
    XWE_RENDER_BACKEND_D3D11 = 4
} XWeRenderBackendKind;

typedef struct XWeRenderBackendInfo XWeRenderBackendInfo;
typedef struct XWeRenderDeviceCreateDesc { uint32_t struct_size; uint32_t validation; uint32_t max_frames_in_flight; char adapter_preference[64]; char application_name[128]; } XWeRenderDeviceCreateDesc;
typedef void* (*XWeRenderCreateDeviceFn)(const XWeRenderDeviceCreateDesc* create_info, XWeRenderBackendInfo* out_info, char* error_text, uint32_t error_capacity);
typedef void (*XWeRenderDestroyDeviceFn)(void* device);

typedef struct XWeRenderBackendApi {
    uint32_t struct_size;
    XWeRenderBackendKind backend;
    XWeRenderCreateDeviceFn create_device;
    XWeRenderDestroyDeviceFn destroy_device;
} XWeRenderBackendApi;

struct XWeRenderBackendInfo {
    uint32_t struct_size;
    XWeRenderBackendKind backend;
    uint32_t api_major;
    uint32_t api_minor;
    char device_name[256];
};

XWE_RENDER_API uint32_t XWeRenderGetAbiVersion(void);
XWE_RENDER_API int32_t XWeRenderValidateBackendInfo(const XWeRenderBackendInfo* info);
/* Loads a platform backend module exporting XWeGetRenderBackendApi (UTF-8 path). The caller must unload
   the module only after all devices created through its API have been destroyed. */
XWE_RENDER_API int32_t XWeRenderLoadBackend(const char* utf8_path,
    XWeRenderBackendApi* out_api, void** out_module);
XWE_RENDER_API void XWeRenderUnloadBackend(void* module);

#ifdef __cplusplus
}
#endif

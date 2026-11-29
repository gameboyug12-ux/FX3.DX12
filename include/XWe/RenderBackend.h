#pragma once

#include <stdint.h>

#if defined(_WIN32)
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
    XWE_RENDER_BACKEND_VULKAN = 2
} XWeRenderBackendKind;

typedef struct XWeRenderBackendInfo {
    uint32_t struct_size;
    XWeRenderBackendKind backend;
    uint32_t api_major;
    uint32_t api_minor;
    char device_name[256];
} XWeRenderBackendInfo;

XWE_RENDER_API uint32_t XWeRenderGetAbiVersion(void);
XWE_RENDER_API int32_t XWeRenderValidateBackendInfo(const XWeRenderBackendInfo* info);

#ifdef __cplusplus
}
#endif

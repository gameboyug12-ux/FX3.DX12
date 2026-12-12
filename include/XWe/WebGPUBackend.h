#pragma once

#include "XWe/RenderBackend.h"

#if defined(_WIN32)
#  if defined(XWE_WEBGPU_BUILD)
#    define XWE_WEBGPU_API __declspec(dllexport)
#  else
#    define XWE_WEBGPU_API __declspec(dllimport)
#  endif
#else
#  define XWE_WEBGPU_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef void* XWeWebGPUDeviceHandle;

/* Creates a WebGPU instance, requests a compatible adapter and device.
   The implementation is built only when a native WebGPU SDK is found. */
XWE_WEBGPU_API XWeWebGPUDeviceHandle
XWeWebGPUCreateDevice(XWeRenderBackendInfo* out_info, char* error_text,
                      uint32_t error_capacity);
XWE_WEBGPU_API void XWeWebGPUDestroyDevice(XWeWebGPUDeviceHandle device);
XWE_WEBGPU_API const XWeRenderBackendApi* XWeGetRenderBackendApi(void);

#ifdef __cplusplus
}
#endif

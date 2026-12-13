#pragma once

#include "XWe/RenderBackend.h"

#if defined(XWE_VK_STATIC)
#  define XWE_VK_API
#elif defined(_WIN32)
#  if defined(XWE_VK_BUILD)
#    define XWE_VK_API __declspec(dllexport)
#  else
#    define XWE_VK_API __declspec(dllimport)
#  endif
#else
#  define XWE_VK_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef void* XWeVulkanDeviceHandle;

/* Creates a Vulkan instance and logical device using the first suitable
   physical device. Returns NULL and writes a diagnostic on failure. */
XWE_VK_API XWeVulkanDeviceHandle
XWeVkCreateDevice(const XWeRenderDeviceCreateDesc* create_info, XWeRenderBackendInfo* out_info, char* error_text, uint32_t error_capacity);

/* Releases the logical device and Vulkan instance created above. */
XWE_VK_API void XWeVkDestroyDevice(XWeVulkanDeviceHandle device);

/* Standard plugin entry point consumed by xwe_render.dll. */
XWE_VK_API const XWeRenderBackendApi* XWeGetRenderBackendApi(void);

#ifdef __cplusplus
}
#endif

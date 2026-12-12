#pragma once
#include <stdint.h>
#if defined(_WIN32)
# if defined(XWE_RENDER_ABI_BUILD)
#  define XWE_RENDER_ABI_API __declspec(dllexport)
# else
#  define XWE_RENDER_ABI_API __declspec(dllimport)
# endif
#else
# define XWE_RENDER_ABI_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define XWE_RENDER_ABI_VERSION 1u
typedef enum XWeRhiBackend { XWE_RHI_UNKNOWN=0,XWE_RHI_D3D12=1,XWE_RHI_VULKAN=2,XWE_RHI_GNM=3,XWE_RHI_WEBGPU=4 } XWeRhiBackend;
typedef enum XWeRhiFormat { XWE_RHI_FORMAT_RGBA8_UNORM=1,XWE_RHI_FORMAT_BGRA8_UNORM=2,XWE_RHI_FORMAT_RGBA16_FLOAT=3,XWE_RHI_FORMAT_D32_FLOAT=4 } XWeRhiFormat;
typedef struct XWeRhiDeviceDesc { uint32_t struct_size,validation,frames_in_flight; void* native_window; char application_name[128]; } XWeRhiDeviceDesc;
typedef struct XWeRhiDeviceInfo { uint32_t struct_size,abi_version; XWeRhiBackend backend; uint32_t feature_bits; char device_name[128]; } XWeRhiDeviceInfo;
typedef struct XWeRhiApi {
 uint32_t struct_size,abi_version; XWeRhiBackend backend;
 void* (*create_device)(const XWeRhiDeviceDesc*,XWeRhiDeviceInfo*,char*,uint32_t);
 void (*destroy_device)(void*);
 int32_t (*begin_frame)(void*);
 int32_t (*end_frame)(void*);
 void (*wait_idle)(void*);
} XWeRhiApi;
/* Backend plugin exports this exact symbol; table and plugin remain valid for device lifetime. */
typedef const XWeRhiApi* (*XWeRhiGetApiFn)(uint32_t requested_abi);
XWE_RENDER_ABI_API uint32_t XWeRhiGetAbiVersion(void);
XWE_RENDER_ABI_API int32_t XWeRhiValidateApi(const XWeRhiApi* api,uint32_t requested_abi);
#ifdef __cplusplus
}
#endif

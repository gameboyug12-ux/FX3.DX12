#pragma once
#include <stdint.h>
#if defined(_WIN32)
# if defined(XWE_RHI2_BUILD)
#  define XWE_RHI2_API __declspec(dllexport)
# else
#  define XWE_RHI2_API __declspec(dllimport)
# endif
#else
# define XWE_RHI2_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define XWE_RHI2_ABI_VERSION 2u
#define XWE_RHI2_NAME_CAPACITY 128u
typedef int32_t XWeRhi2Result;
enum { XWE_RHI2_SUCCESS=0, XWE_RHI2_ERROR_INVALID_ARGUMENT=-1, XWE_RHI2_ERROR_UNSUPPORTED=-2, XWE_RHI2_ERROR_OUT_OF_MEMORY=-3, XWE_RHI2_ERROR_DEVICE_LOST=-4, XWE_RHI2_ERROR_BACKEND=-5, XWE_RHI2_ERROR_TIMEOUT=-6, XWE_RHI2_ERROR_ABI_MISMATCH=-7 };
typedef enum XWeRhi2Backend { XWE_RHI2_BACKEND_NULL=0, XWE_RHI2_BACKEND_D3D12=1, XWE_RHI2_BACKEND_VULKAN=2, XWE_RHI2_BACKEND_XBOX_GDK=3, XWE_RHI2_BACKEND_PS5_GNM=4, XWE_RHI2_BACKEND_WEBGPU=5, XWE_RHI2_BACKEND_METAL=6, XWE_RHI2_BACKEND_GLES=7, XWE_RHI2_BACKEND_PS4_GNM=8 } XWeRhi2Backend;
typedef enum XWeRhi2Format { XWE_RHI2_FORMAT_UNKNOWN=0, XWE_RHI2_FORMAT_RGBA8_UNORM=1, XWE_RHI2_FORMAT_BGRA8_UNORM=2, XWE_RHI2_FORMAT_RGBA16_FLOAT=3, XWE_RHI2_FORMAT_D32_FLOAT=4, XWE_RHI2_FORMAT_D24S8=5, XWE_RHI2_FORMAT_R8_UNORM=6, XWE_RHI2_FORMAT_R32_UINT=7 } XWeRhi2Format;
typedef uint64_t XWeRhi2Handle;
typedef struct XWeRhi2DeviceDesc { uint32_t struct_size,flags,frames_in_flight,reserved; void* platform_window; const char* application_name; const char* engine_name; } XWeRhi2DeviceDesc;
typedef struct XWeRhi2DeviceInfo { uint32_t struct_size,abi_version; XWeRhi2Backend backend; uint64_t capability_bits; uint32_t max_frames_in_flight,reserved; char adapter_name[XWE_RHI2_NAME_CAPACITY]; } XWeRhi2DeviceInfo;
typedef struct XWeRhi2BufferDesc { uint32_t struct_size,usage; uint64_t size,alignment; } XWeRhi2BufferDesc;
typedef struct XWeRhi2TextureDesc { uint32_t struct_size,width,height,depth,mip_levels,array_layers,sample_count; XWeRhi2Format format; uint32_t usage; } XWeRhi2TextureDesc;
typedef struct XWeRhi2SwapchainDesc { uint32_t struct_size,width,height,image_count,flags; XWeRhi2Format format; void* platform_window; } XWeRhi2SwapchainDesc;
typedef struct XWeRhi2PipelineDesc { uint32_t struct_size,pipeline_type,flags; const void* bytecode; uint64_t bytecode_size; const void* layout_blob; uint64_t layout_blob_size; } XWeRhi2PipelineDesc;
typedef struct XWeRhi2Api {
 uint32_t struct_size,abi_version; XWeRhi2Backend backend; uint32_t reserved;
 XWeRhi2Result (*create_device)(const XWeRhi2DeviceDesc*,XWeRhi2Handle*,XWeRhi2DeviceInfo*,char*,uint32_t);
 void (*destroy_device)(XWeRhi2Handle);
 XWeRhi2Result (*create_buffer)(XWeRhi2Handle,const XWeRhi2BufferDesc*,XWeRhi2Handle*);
 XWeRhi2Result (*create_texture)(XWeRhi2Handle,const XWeRhi2TextureDesc*,XWeRhi2Handle*);
 void (*destroy_resource)(XWeRhi2Handle,XWeRhi2Handle);
 XWeRhi2Result (*create_pipeline)(XWeRhi2Handle,const XWeRhi2PipelineDesc*,XWeRhi2Handle*);
 void (*destroy_pipeline)(XWeRhi2Handle,XWeRhi2Handle);
 XWeRhi2Result (*create_command_list)(XWeRhi2Handle,XWeRhi2Handle*);
 XWeRhi2Result (*begin_command_list)(XWeRhi2Handle,XWeRhi2Handle);
 XWeRhi2Result (*end_command_list)(XWeRhi2Handle,XWeRhi2Handle);
 void (*destroy_command_list)(XWeRhi2Handle,XWeRhi2Handle);
 XWeRhi2Result (*submit)(XWeRhi2Handle,const XWeRhi2Handle*,uint32_t,uint64_t*);
 XWeRhi2Result (*wait_fence)(XWeRhi2Handle,uint64_t,uint64_t);
 XWeRhi2Result (*create_swapchain)(XWeRhi2Handle,const XWeRhi2SwapchainDesc*,XWeRhi2Handle*);
 XWeRhi2Result (*present)(XWeRhi2Handle,XWeRhi2Handle,uint32_t);
 void (*destroy_swapchain)(XWeRhi2Handle,XWeRhi2Handle);
 XWeRhi2Result (*wait_idle)(XWeRhi2Handle);
} XWeRhi2Api;
typedef const XWeRhi2Api* (*XWeRhi2GetApiFn)(uint32_t requested_abi);
XWE_RHI2_API uint32_t XWeRhi2GetAbiVersion(void);
XWE_RHI2_API XWeRhi2Result XWeRhi2ValidateApi(const XWeRhi2Api*,uint32_t requested_abi);
#ifdef __cplusplus
}
#endif

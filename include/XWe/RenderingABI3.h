#pragma once
#include <stdint.h>
#if defined(_WIN32)
# if defined(XWE_RENDER_ABI3_STATIC)
#  define XWE_RENDER_ABI3_API
# elif defined(XWE_RENDER_ABI3_BUILD)
#  define XWE_RENDER_ABI3_API __declspec(dllexport)
# else
#  define XWE_RENDER_ABI3_API __declspec(dllimport)
# endif
#else
# define XWE_RENDER_ABI3_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define XWE_RENDER_ABI3_VERSION 3u
#define XWE_RENDER_ABI3_MAX_NAME 128u
typedef int32_t XWeRender3Result;
enum { XWE_RENDER3_OK=0, XWE_RENDER3_INVALID=-1, XWE_RENDER3_UNSUPPORTED=-2, XWE_RENDER3_OOM=-3, XWE_RENDER3_DEVICE_LOST=-4, XWE_RENDER3_TIMEOUT=-5, XWE_RENDER3_BACKEND_ERROR=-6, XWE_RENDER3_ABI_MISMATCH=-7 };
typedef uint64_t XWeRender3Handle;
typedef enum XWeRender3Backend { XWE_RENDER3_D3D12=1, XWE_RENDER3_VULKAN=2, XWE_RENDER3_METAL=3, XWE_RENDER3_WEBGPU=4, XWE_RENDER3_NULL=5 } XWeRender3Backend;
typedef enum XWeRender3Format { XWE_RENDER3_RGBA8=1, XWE_RENDER3_BGRA8=2, XWE_RENDER3_RGBA16F=3, XWE_RENDER3_D32F=4, XWE_RENDER3_D24S8=5 } XWeRender3Format;
typedef enum XWeRender3ResourceState { XWE_RENDER3_STATE_UNDEFINED=0, XWE_RENDER3_STATE_COMMON=1, XWE_RENDER3_STATE_RENDER_TARGET=2, XWE_RENDER3_STATE_DEPTH_WRITE=3, XWE_RENDER3_STATE_SHADER_READ=4, XWE_RENDER3_STATE_UNORDERED_ACCESS=5, XWE_RENDER3_STATE_COPY_SRC=6, XWE_RENDER3_STATE_COPY_DST=7, XWE_RENDER3_STATE_PRESENT=8, XWE_RENDER3_STATE_VERTEX_BUFFER=9, XWE_RENDER3_STATE_INDEX_BUFFER=10 } XWeRender3ResourceState;
typedef struct XWeRender3DeviceDesc { uint32_t struct_size,flags,frames_in_flight; void* native_window; const char* app_name; } XWeRender3DeviceDesc;
typedef struct XWeRender3BufferDesc { uint32_t struct_size,usage; uint64_t size; } XWeRender3BufferDesc;
typedef struct XWeRender3TextureDesc { uint32_t struct_size,width,height,layers,mips,samples,format,usage; } XWeRender3TextureDesc;
typedef struct XWeRender3SwapchainDesc { uint32_t struct_size,width,height,image_count,format; void* native_window; } XWeRender3SwapchainDesc;
typedef struct XWeRender3ShaderDesc { uint32_t struct_size,stage; const char* entry; const void* code; uint64_t code_size; const char* target; } XWeRender3ShaderDesc;
typedef struct XWeRender3GraphicsPipelineDesc { uint32_t struct_size; XWeRender3Handle vertex_shader,pixel_shader,layout; uint32_t color_format,depth_format,cull_mode,blend_mode,depth_test,depth_write; } XWeRender3GraphicsPipelineDesc;
typedef struct XWeRender3ComputePipelineDesc { uint32_t struct_size; XWeRender3Handle shader,layout; } XWeRender3ComputePipelineDesc;
typedef struct XWeRender3Api {
 uint32_t struct_size,abi_version,backend,reserved;
 XWeRender3Result (*create_device)(const XWeRender3DeviceDesc*,XWeRender3Handle*,char*,uint32_t);
 void (*destroy_device)(XWeRender3Handle);
 XWeRender3Result (*create_buffer)(XWeRender3Handle,const XWeRender3BufferDesc*,XWeRender3Handle*);
 XWeRender3Result (*create_texture)(XWeRender3Handle,const XWeRender3TextureDesc*,XWeRender3Handle*);
 void (*destroy_resource)(XWeRender3Handle,XWeRender3Handle);
 XWeRender3Result (*create_shader)(XWeRender3Handle,const XWeRender3ShaderDesc*,XWeRender3Handle*);
 XWeRender3Result (*create_graphics_pipeline)(XWeRender3Handle,const XWeRender3GraphicsPipelineDesc*,XWeRender3Handle*);
 XWeRender3Result (*create_compute_pipeline)(XWeRender3Handle,const XWeRender3ComputePipelineDesc*,XWeRender3Handle*);
 void (*destroy_pipeline)(XWeRender3Handle,XWeRender3Handle);
 XWeRender3Result (*create_swapchain)(XWeRender3Handle,const XWeRender3SwapchainDesc*,XWeRender3Handle*);
 void (*destroy_swapchain)(XWeRender3Handle,XWeRender3Handle);
 XWeRender3Result (*acquire)(XWeRender3Handle,XWeRender3Handle,uint32_t*,uint64_t*);
 XWeRender3Result (*begin_commands)(XWeRender3Handle,XWeRender3Handle*);
 XWeRender3Result (*barrier)(XWeRender3Handle,XWeRender3Handle,XWeRender3Handle,uint32_t,uint32_t);
 XWeRender3Result (*begin_render_pass)(XWeRender3Handle,XWeRender3Handle,const XWeRender3Handle*,uint32_t,XWeRender3Handle,float,uint8_t);
 XWeRender3Result (*end_render_pass)(XWeRender3Handle,XWeRender3Handle);
 XWeRender3Result (*bind_graphics_pipeline)(XWeRender3Handle,XWeRender3Handle,XWeRender3Handle);
 XWeRender3Result (*bind_compute_pipeline)(XWeRender3Handle,XWeRender3Handle,XWeRender3Handle);
 XWeRender3Result (*bind_vertex_buffer)(XWeRender3Handle,XWeRender3Handle,uint32_t,XWeRender3Handle,uint64_t,uint32_t);
 XWeRender3Result (*bind_index_buffer)(XWeRender3Handle,XWeRender3Handle,XWeRender3Handle,uint64_t,uint32_t);
 XWeRender3Result (*draw)(XWeRender3Handle,XWeRender3Handle,uint32_t,uint32_t,uint32_t,uint32_t);
 XWeRender3Result (*draw_indexed)(XWeRender3Handle,XWeRender3Handle,uint32_t,uint32_t,uint32_t,int32_t,uint32_t);
 XWeRender3Result (*dispatch)(XWeRender3Handle,XWeRender3Handle,uint32_t,uint32_t,uint32_t);
 XWeRender3Result (*end_commands)(XWeRender3Handle,XWeRender3Handle);
 XWeRender3Result (*submit)(XWeRender3Handle,XWeRender3Handle,uint64_t*);
 XWeRender3Result (*wait_fence)(XWeRender3Handle,uint64_t,uint64_t);
 XWeRender3Result (*present)(XWeRender3Handle,XWeRender3Handle,uint32_t,uint64_t);
 XWeRender3Result (*resize_swapchain)(XWeRender3Handle,XWeRender3Handle,uint32_t,uint32_t);
 XWeRender3Result (*wait_idle)(XWeRender3Handle);
} XWeRender3Api;
XWE_RENDER_ABI3_API XWeRender3Result XWeRender3ValidateApi(const XWeRender3Api*,uint32_t);
#ifdef __cplusplus
}
#endif

#pragma once
#include <stdint.h>
#include "XWe/RenderBackend.h"
#if defined(_WIN32)
# if defined(XWE_RESOURCE_BUILD)
#  define XWE_RESOURCE_API __declspec(dllexport)
# else
#  define XWE_RESOURCE_API __declspec(dllimport)
# endif
#else
# define XWE_RESOURCE_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define XWE_RESOURCE_ABI_VERSION 1u
#define XWE_RESOURCE_CONFIG_MAX_PATH 1024u
typedef struct XWeResourceConfig {
 uint32_t struct_size; uint32_t abi_version;
 char backend_module[XWE_RESOURCE_CONFIG_MAX_PATH];
 char backend_name[32]; char adapter_preference[32]; char application_name[128];
 uint32_t validation; uint32_t allow_fallback;
 uint32_t max_frames_in_flight; uint32_t reserved;
} XWeResourceConfig;
typedef struct XWeResourceCreateInfo {
 uint32_t struct_size; const char* utf8_config_path;
 const XWeResourceConfig* config_override;
} XWeResourceCreateInfo;
typedef struct XWeResourceContext XWeResourceContext;
typedef struct XWeResourceApi {
 uint32_t struct_size; uint32_t abi_version;
 XWeResourceContext* (*create)(const XWeResourceCreateInfo*,char*,uint32_t);
 void (*destroy)(XWeResourceContext*);
 XWeRenderBackendKind (*backend)(const XWeResourceContext*);
 const XWeRenderBackendInfo* (*device_info)(const XWeResourceContext*);
} XWeResourceApi;
XWE_RESOURCE_API uint32_t XWeResourceGetAbiVersion(void);
XWE_RESOURCE_API const XWeResourceApi* XWeResourceGetApi(void);
XWE_RESOURCE_API XWeResourceContext* XWeResourceCreate(const XWeResourceCreateInfo*,char*,uint32_t);
XWE_RESOURCE_API void XWeResourceDestroy(XWeResourceContext*);
XWE_RESOURCE_API XWeRenderBackendKind XWeResourceGetBackend(const XWeResourceContext*);
XWE_RESOURCE_API const XWeRenderBackendInfo* XWeResourceGetDeviceInfo(const XWeResourceContext*);
#ifdef __cplusplus
}
#endif

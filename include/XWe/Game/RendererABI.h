#pragma once

#include "XWe/RenderBackend.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Game-facing renderer facade ABI (v1).
   This is a device/backend-selection layer above the native backend plugin ABI.
   It does not yet expose command lists, swapchains or draw submission. */
#define XWE_GAME_RENDERER_ABI_VERSION 1u

typedef struct XWeGameRenderer XWeGameRenderer;

typedef struct XWeGameRendererCreateInfo {
    uint32_t struct_size;
    XWeRenderBackendKind backend;
    const char* backend_module_path; /* UTF-8 path to xwedx12/xwedx11/xwevk/xwegpu */
    const XWeRenderDeviceCreateDesc* device_desc;
} XWeGameRendererCreateInfo;

typedef struct XWeGameRendererInfo {
    uint32_t struct_size;
    uint32_t abi_version;
    XWeRenderBackendKind backend;
    XWeRenderBackendInfo device;
} XWeGameRendererInfo;

/* Returns nullptr and writes a diagnostic when loading/creation fails. */
XWeGameRenderer* XWeGameRendererCreate(
    const XWeGameRendererCreateInfo* create_info,
    char* error_text, uint32_t error_capacity);
void XWeGameRendererDestroy(XWeGameRenderer* renderer);
int32_t XWeGameRendererGetInfo(
    const XWeGameRenderer* renderer, XWeGameRendererInfo* out_info);
void* XWeGameRendererGetNativeDevice(XWeGameRenderer* renderer);
uint32_t XWeGameRendererGetAbiVersion(void);

#ifdef __cplusplus
}
#endif

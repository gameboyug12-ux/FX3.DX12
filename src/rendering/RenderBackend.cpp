#include "XWe/RenderBackend.h"
#include <cstddef>

extern "C" XWE_RENDER_API uint32_t XWeRenderGetAbiVersion(void) {
    return 1;
}

extern "C" XWE_RENDER_API int32_t
XWeRenderValidateBackendInfo(const XWeRenderBackendInfo* info) {
    if (info == nullptr || info->struct_size < sizeof(XWeRenderBackendInfo)) return 0;
    return info->backend == XWE_RENDER_BACKEND_D3D12 ||
           info->backend == XWE_RENDER_BACKEND_VULKAN;
}

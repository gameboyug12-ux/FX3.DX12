#include "XWe/CommonRenderABI2.h"
extern "C" XWE_RHI2_API uint32_t XWeRhi2GetAbiVersion(){ return XWE_RHI2_ABI_VERSION; }
extern "C" XWE_RHI2_API XWeRhi2Result XWeRhi2ValidateApi(const XWeRhi2Api* a,uint32_t v){
 if(!a || v!=XWE_RHI2_ABI_VERSION || a->abi_version!=v || a->struct_size<sizeof(XWeRhi2Api)) return XWE_RHI2_ERROR_ABI_MISMATCH;
 if(a->backend<XWE_RHI2_BACKEND_NULL || a->backend>XWE_RHI2_BACKEND_PS4_GNM) return XWE_RHI2_ERROR_INVALID_ARGUMENT;
 if(!a->create_device||!a->destroy_device||!a->create_buffer||!a->create_texture||!a->destroy_resource||!a->create_pipeline||!a->destroy_pipeline||!a->create_command_list||!a->begin_command_list||!a->end_command_list||!a->destroy_command_list||!a->submit||!a->wait_fence||!a->create_swapchain||!a->present||!a->destroy_swapchain||!a->wait_idle) return XWE_RHI2_ERROR_INVALID_ARGUMENT;
 return XWE_RHI2_SUCCESS;
}

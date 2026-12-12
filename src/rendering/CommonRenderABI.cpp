#include "XWe/CommonRenderABI.h"
extern "C" XWE_RENDER_ABI_API uint32_t XWeRhiGetAbiVersion(){return XWE_RENDER_ABI_VERSION;}
extern "C" XWE_RENDER_ABI_API int32_t XWeRhiValidateApi(const XWeRhiApi*a,uint32_t v){
 if(!a||v!=XWE_RENDER_ABI_VERSION||a->struct_size<sizeof(XWeRhiApi)||a->abi_version!=v)return 0;
 if(a->backend<XWE_RHI_D3D12||a->backend>XWE_RHI_WEBGPU||!a->create_device||!a->destroy_device||!a->begin_frame||!a->end_frame||!a->wait_idle)return 0;
 return 1;
}

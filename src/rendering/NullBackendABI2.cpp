#include "XWe/CommonRenderABI2.h"
#include <cstring>
namespace {
XWeRhi2Result unsupported(){ return XWE_RHI2_ERROR_UNSUPPORTED; }
XWeRhi2Result create_device(const XWeRhi2DeviceDesc*,XWeRhi2Handle*,XWeRhi2DeviceInfo*,char*,uint32_t){return unsupported();}
void destroy_device(XWeRhi2Handle){}
XWeRhi2Result create_buffer(XWeRhi2Handle,const XWeRhi2BufferDesc*,XWeRhi2Handle*){return unsupported();}
XWeRhi2Result create_texture(XWeRhi2Handle,const XWeRhi2TextureDesc*,XWeRhi2Handle*){return unsupported();}
void destroy_resource(XWeRhi2Handle,XWeRhi2Handle){}
XWeRhi2Result create_pipeline(XWeRhi2Handle,const XWeRhi2PipelineDesc*,XWeRhi2Handle*){return unsupported();}
void destroy_pipeline(XWeRhi2Handle,XWeRhi2Handle){}
XWeRhi2Result create_command_list(XWeRhi2Handle,XWeRhi2Handle*){return unsupported();}
XWeRhi2Result begin_command_list(XWeRhi2Handle,XWeRhi2Handle){return unsupported();}
XWeRhi2Result end_command_list(XWeRhi2Handle,XWeRhi2Handle){return unsupported();}
void destroy_command_list(XWeRhi2Handle,XWeRhi2Handle){}
XWeRhi2Result submit(XWeRhi2Handle,const XWeRhi2Handle*,uint32_t,uint64_t*){return unsupported();}
XWeRhi2Result wait_fence(XWeRhi2Handle,uint64_t,uint64_t){return unsupported();}
XWeRhi2Result create_swapchain(XWeRhi2Handle,const XWeRhi2SwapchainDesc*,XWeRhi2Handle*){return unsupported();}
XWeRhi2Result present(XWeRhi2Handle,XWeRhi2Handle,uint32_t){return unsupported();}
void destroy_swapchain(XWeRhi2Handle,XWeRhi2Handle){}
XWeRhi2Result wait_idle(XWeRhi2Handle){return unsupported();}
}
extern "C" XWE_RHI2_API const XWeRhi2Api* XWeRhi2GetNullApi(uint32_t requested){
 static const XWeRhi2Api api={sizeof(XWeRhi2Api),XWE_RHI2_ABI_VERSION,XWE_RHI2_BACKEND_NULL,0,
 create_device,destroy_device,create_buffer,create_texture,destroy_resource,create_pipeline,destroy_pipeline,
 create_command_list,begin_command_list,end_command_list,destroy_command_list,submit,wait_fence,create_swapchain,present,destroy_swapchain,wait_idle};
 return requested==XWE_RHI2_ABI_VERSION?&api:nullptr;
}

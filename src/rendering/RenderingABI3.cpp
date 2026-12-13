#include "XWe/RenderingABI3.h"
extern "C" XWE_RENDER_ABI3_API XWeRender3Result
XWeRender3ValidateApi(const XWeRender3Api* a,uint32_t requested){
 if(!a || requested!=XWE_RENDER_ABI3_VERSION || a->abi_version!=requested ||
    a->struct_size<sizeof(XWeRender3Api)) return XWE_RENDER3_ABI_MISMATCH;
 if(a->backend<XWE_RENDER3_D3D12 || a->backend>XWE_RENDER3_NULL) return XWE_RENDER3_INVALID;
#define REQUIRED(fn) if(!a->fn) return XWE_RENDER3_INVALID
 REQUIRED(create_device); REQUIRED(destroy_device); REQUIRED(create_buffer);
 REQUIRED(create_texture); REQUIRED(destroy_resource); REQUIRED(create_shader);
 REQUIRED(create_graphics_pipeline); REQUIRED(create_compute_pipeline);
 REQUIRED(destroy_pipeline); REQUIRED(create_swapchain); REQUIRED(destroy_swapchain);
 REQUIRED(acquire); REQUIRED(begin_commands); REQUIRED(barrier);
 REQUIRED(begin_render_pass); REQUIRED(end_render_pass); REQUIRED(bind_graphics_pipeline);
 REQUIRED(bind_compute_pipeline); REQUIRED(bind_vertex_buffer); REQUIRED(bind_index_buffer);
 REQUIRED(draw); REQUIRED(draw_indexed); REQUIRED(dispatch); REQUIRED(end_commands);
 REQUIRED(submit); REQUIRED(wait_fence); REQUIRED(present); REQUIRED(resize_swapchain);
 REQUIRED(wait_idle);
#undef REQUIRED
 return XWE_RENDER3_OK;
}

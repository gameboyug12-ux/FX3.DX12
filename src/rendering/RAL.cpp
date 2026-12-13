#include "XWe/RAL.h"
#include <new>
#include <cstring>
struct XWeRALContext { XWeRender3Api api; uint32_t backend; };
extern "C" XWE_RAL_API uint32_t XWeRALGetAbiVersion(void) { return XWE_RAL_ABI_VERSION; }
extern "C" XWE_RAL_API XWeRender3Result XWeRALCreate(const XWeRALDesc* d, XWeRALContext** out) {
    if (!out) return XWE_RENDER3_INVALID;
    *out=nullptr;
    if (!d || d->struct_size<sizeof(XWeRALDesc) || d->abi_version!=XWE_RAL_ABI_VERSION || !d->backend_api)
        return XWE_RENDER3_ABI_MISMATCH;
    auto result=XWeRender3ValidateApi(d->backend_api,XWE_RENDER_ABI3_VERSION);
    if(result!=XWE_RENDER3_OK) return result;
    if(d->required_backend && d->required_backend!=d->backend_api->backend) return XWE_RENDER3_UNSUPPORTED;
    auto* c=new(std::nothrow) XWeRALContext{};
    if(!c) return XWE_RENDER3_OOM;
    std::memcpy(&c->api,d->backend_api,sizeof(XWeRender3Api));
    c->backend=c->api.backend; *out=c; return XWE_RENDER3_OK;
}
extern "C" XWE_RAL_API void XWeRALDestroy(XWeRALContext* c) { delete c; }
extern "C" XWE_RAL_API uint32_t XWeRALGetBackend(const XWeRALContext* c) { return c?c->backend:0; }
extern "C" XWE_RAL_API const XWeRender3Api* XWeRALGetBackendApi(const XWeRALContext* c) { return c?&c->api:nullptr; }

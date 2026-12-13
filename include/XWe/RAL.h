#pragma once
#include <stdint.h>
#include "XWe/RenderingABI3.h"

#if defined(_WIN32)
# if defined(XWE_RAL_BUILD)
#  define XWE_RAL_API __declspec(dllexport)
# else
#  define XWE_RAL_API __declspec(dllimport)
# endif
#else
# define XWE_RAL_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define XWE_RAL_ABI_VERSION 1u
typedef struct XWeRALContext XWeRALContext;
typedef struct XWeRALDesc {
    uint32_t struct_size;
    uint32_t abi_version;
    const XWeRender3Api* backend_api;
    uint32_t required_backend;
    uint32_t flags;
} XWeRALDesc;
/* The RAL owns a validated copy of the function table, not the backend/device. */
XWE_RAL_API uint32_t XWeRALGetAbiVersion(void);
XWE_RAL_API XWeRender3Result XWeRALCreate(const XWeRALDesc*, XWeRALContext**);
XWE_RAL_API void XWeRALDestroy(XWeRALContext*);
XWE_RAL_API uint32_t XWeRALGetBackend(const XWeRALContext*);
XWE_RAL_API const XWeRender3Api* XWeRALGetBackendApi(const XWeRALContext*);
#ifdef __cplusplus
}
#endif

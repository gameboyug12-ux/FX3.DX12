#pragma once
#include <stdint.h>
#include "XWe/AbiExport.h"
#ifdef __cplusplus
extern "C" {
#endif
#if defined(XWE_UI_ABI_STATIC)
#  define XWE_UI_API
#elif defined(_WIN32) && defined(XWE_UI_ABI_BUILD)
#  define XWE_UI_API __declspec(dllexport)
#elif defined(_WIN32)
#  define XWE_UI_API __declspec(dllimport)
#else
#  define XWE_UI_API __attribute__((visibility("default")))
#endif
#define XWE_UI_ABI_VERSION 1u
typedef int32_t XWeUiResult;
enum { XWE_UI_SUCCESS=0, XWE_UI_INVALID_ARGUMENT=-1, XWE_UI_ABI_MISMATCH=-2, XWE_UI_UNSUPPORTED=-3, XWE_UI_BACKEND_ERROR=-4 };
typedef enum XWeUiCommandKind { XWE_UI_FILLED_RECT=0, XWE_UI_BORDER=1, XWE_UI_TEXT=2, XWE_UI_LINE=3 } XWeUiCommandKind;
typedef struct XWeUiRect { float x,y,w,h; } XWeUiRect;
typedef struct XWeUiColor { float r,g,b,a; } XWeUiColor;
typedef struct XWeUiCommand { uint32_t kind; XWeUiRect rect; XWeUiColor color; float thickness; const char* utf8; uint32_t utf8_bytes; } XWeUiCommand;
typedef struct XWeUiDrawList { uint32_t struct_size,abi_version; uint32_t display_width,display_height; const XWeUiCommand* commands; uint32_t command_count; } XWeUiDrawList;
// Backend implementer translates this stable draw-list ABI into native GPU batches.
typedef struct XWeUiBackendApi {
 uint32_t struct_size,abi_version;
 uint32_t backend_id,reserved;
 XWeUiResult (*submit_draw_list)(uint64_t device,const XWeUiDrawList* draw_list);
} XWeUiBackendApi;
XWE_UI_API XWeUiResult XWeUiValidateBackendApi(const XWeUiBackendApi*,uint32_t requested_abi);
XWE_UI_API XWeUiResult XWeUiSubmit(const XWeUiBackendApi*,uint64_t device,const XWeUiDrawList*);
#ifdef __cplusplus
}
#endif

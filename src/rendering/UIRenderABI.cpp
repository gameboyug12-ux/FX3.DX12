#include "XWe/UIRenderABI.h"
extern "C" XWeUiResult XWeUiValidateBackendApi(const XWeUiBackendApi* a,uint32_t v){
 if(!a||v!=XWE_UI_ABI_VERSION||a->abi_version!=v||a->struct_size<sizeof(XWeUiBackendApi))return XWE_UI_ABI_MISMATCH;
 if(!a->submit_draw_list)return XWE_UI_INVALID_ARGUMENT;return XWE_UI_SUCCESS;
}
extern "C" XWeUiResult XWeUiSubmit(const XWeUiBackendApi* a,uint64_t device,const XWeUiDrawList* d){
 if(XWeUiValidateBackendApi(a,XWE_UI_ABI_VERSION)!=XWE_UI_SUCCESS)return XWE_UI_ABI_MISMATCH;
 if(!d||d->struct_size<sizeof(XWeUiDrawList)||d->abi_version!=XWE_UI_ABI_VERSION||(!d->commands&&d->command_count))return XWE_UI_INVALID_ARGUMENT;
 for(uint32_t i=0;i<d->command_count;++i){const auto& c=d->commands[i];if(c.kind>XWE_UI_LINE)return XWE_UI_INVALID_ARGUMENT;if(c.kind==XWE_UI_TEXT&&(!c.utf8&&c.utf8_bytes))return XWE_UI_INVALID_ARGUMENT;}
 return a->submit_draw_list(device,d);
}

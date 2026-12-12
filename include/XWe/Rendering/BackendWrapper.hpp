#pragma once
#include "XWe/CommonRenderABI2.h"
#ifdef __cplusplus
namespace XWe {
class RhiBackendWrapper final {
public:
 explicit RhiBackendWrapper(const XWeRhi2Api* api, XWeRhi2Backend expected) noexcept : api_(api), result_(XWeRhi2ValidateApi(api, XWE_RHI2_ABI_VERSION)) {
  if(result_==XWE_RHI2_SUCCESS && api_->backend!=expected){api_=nullptr;result_=XWE_RHI2_ERROR_INVALID_ARGUMENT;}
 }
 bool valid() const noexcept{return result_==XWE_RHI2_SUCCESS;}
 XWeRhi2Result status() const noexcept{return result_;}
 const XWeRhi2Api* api() const noexcept{return valid()?api_:nullptr;}
 XWeRhi2Backend backend() const noexcept{return valid()?api_->backend:XWE_RHI2_BACKEND_NULL;}
private: const XWeRhi2Api* api_{}; XWeRhi2Result result_{XWE_RHI2_ERROR_INVALID_ARGUMENT};
};
RhiBackendWrapper ValidateD3D12Backend(const XWeRhi2Api*) noexcept;
RhiBackendWrapper ValidateMetalBackend(const XWeRhi2Api*) noexcept;
}
#endif

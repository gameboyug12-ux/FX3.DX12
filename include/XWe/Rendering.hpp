#pragma once
#include "XWe/CommonRenderABI.h"
#include <cstdint>
#include <stdexcept>
#include <utility>
namespace XWe::RHI {
class Device {
 void* p_{}; const XWeRhiApi* api_{};
public:
 Device(const XWeRhiApi* api,const XWeRhiDeviceDesc& desc,XWeRhiDeviceInfo& info,char* error,uint32_t cap):api_(api){
  if(!XWeRhiValidateApi(api,XWE_RENDER_ABI_VERSION))throw std::invalid_argument("invalid XWe RHI ABI");
  p_=api_->create_device(&desc,&info,error,cap);if(!p_)throw std::runtime_error(error&&cap?error:"RHI device creation failed");
 }
 ~Device(){reset();} Device(const Device&)=delete;Device& operator=(const Device&)=delete;
 Device(Device&& o)noexcept:p_(std::exchange(o.p_,nullptr)),api_(std::exchange(o.api_,nullptr)){}
 Device& operator=(Device&& o)noexcept{if(this!=&o){reset();p_=std::exchange(o.p_,nullptr);api_=std::exchange(o.api_,nullptr);}return *this;}
 void reset()noexcept{if(p_&&api_)api_->destroy_device(p_);p_=nullptr;}
 bool begin_frame(){return p_&&api_->begin_frame(p_)!=0;}
 bool end_frame(){return p_&&api_->end_frame(p_)!=0;}
 void wait_idle(){if(p_)api_->wait_idle(p_);}
 void* native()const noexcept{return p_;}
};
}

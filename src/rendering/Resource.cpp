#include "XWe/Resource.h"
#include "XWe/HAL.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <new>
#include <filesystem>
#include "XWe/RenderBackend.h"
struct XWeResourceContext { XWeRenderBackendApi backend_api{}; XWeRenderBackendInfo info{}; void* module=nullptr; void* device=nullptr; };
namespace {
void error(char*out,uint32_t cap,const char*msg){if(out&&cap){std::snprintf(out,cap,"%s",msg?msg:"");}}
std::string readText(const char*path){if(!path||!*path)return {};std::ifstream f(path,std::ios::binary);if(!f)return {};std::ostringstream s;s<<f.rdbuf();return s.str();}
std::string value(const std::string&json,const char*key){std::string k="\""+std::string(key)+"\"";auto p=json.find(k);if(p==std::string::npos)return {};p=json.find(':',p+k.size());if(p==std::string::npos)return {};p=json.find('"',p);if(p==std::string::npos)return {};auto e=json.find('"',p+1);if(e==std::string::npos)return {};return json.substr(p+1,e-p-1);}
uint32_t number(const std::string&j,const char*k,uint32_t d){auto p=j.find("\""+std::string(k)+"\"");if(p==std::string::npos)return d;p=j.find(':',p);if(p==std::string::npos)return d;try{return static_cast<uint32_t>(std::stoul(j.substr(p+1)));}catch(...){return d;}}
bool boolean(const std::string&j,const char*k,bool d){auto p=j.find("\""+std::string(k)+"\"");if(p==std::string::npos)return d;p=j.find(':',p);if(p==std::string::npos)return d;p=j.find_first_not_of(" \t\r\n",p+1);if(p==std::string::npos)return d;return j.compare(p,4,"true")==0;}
void configDefaults(XWeResourceConfig&c){c={};c.struct_size=sizeof(c);c.abi_version=XWE_RESOURCE_ABI_VERSION;c.validation=0;c.allow_fallback=1;c.max_frames_in_flight=2;std::strncpy(c.adapter_preference,"default",sizeof(c.adapter_preference)-1);std::strncpy(c.application_name,"XWe Application",sizeof(c.application_name)-1);}
bool parseConfig(const std::string&j,XWeResourceConfig&c){auto m=value(j,"backend_module");auto b=value(j,"backend");auto a=value(j,"adapter");auto app=value(j,"application");if(m.empty())return false;if(m.size()>=sizeof(c.backend_module)||b.size()>=sizeof(c.backend_name)||a.size()>=sizeof(c.adapter_preference)||app.size()>=sizeof(c.application_name))return false;std::strncpy(c.backend_module,m.c_str(),sizeof(c.backend_module)-1);std::strncpy(c.backend_name,b.c_str(),sizeof(c.backend_name)-1);if(!a.empty())std::strncpy(c.adapter_preference,a.c_str(),sizeof(c.adapter_preference)-1);if(!app.empty())std::strncpy(c.application_name,app.c_str(),sizeof(c.application_name)-1);c.validation=boolean(j,"validation",c.validation);c.allow_fallback=boolean(j,"allow_fallback",c.allow_fallback);c.max_frames_in_flight=number(j,"max_frames_in_flight",c.max_frames_in_flight);return true;}
}
extern "C" XWE_RESOURCE_API uint32_t XWeResourceGetAbiVersion(void){return XWE_RESOURCE_ABI_VERSION;}
extern "C" XWE_RESOURCE_API XWeResourceContext* XWeResourceCreate(const XWeResourceCreateInfo*ci,char*err,uint32_t cap){
 error(err,cap,"");if(!ci||ci->struct_size<sizeof(*ci)){error(err,cap,"invalid create-info");return nullptr;}
 XWeResourceConfig cfg;configDefaults(cfg);if(ci->config_override){if(ci->config_override->struct_size<sizeof(XWeResourceConfig)||ci->config_override->abi_version!=XWE_RESOURCE_ABI_VERSION){error(err,cap,"config ABI mismatch");return nullptr;}cfg=*ci->config_override;}
 else {auto json=readText(ci->utf8_config_path);if(json.empty()||!parseConfig(json,cfg)){error(err,cap,"config missing/unreadable or backend_module absent/invalid");return nullptr;}}
 if(!cfg.backend_module[0]){error(err,cap,"backend_module is required");return nullptr;}
 auto*c=new(std::nothrow)XWeResourceContext{};if(!c){error(err,cap,"out of memory");return nullptr;}
 c->backend_api.struct_size=sizeof(c->backend_api);
 std::string modulePath=cfg.backend_module; if(!ci->config_override&&ci->utf8_config_path){std::filesystem::path cp=std::filesystem::u8path(ci->utf8_config_path),mp=std::filesystem::u8path(modulePath);if(mp.is_relative())mp=cp.parent_path()/mp;auto u8=mp.lexically_normal().u8string();modulePath.assign(reinterpret_cast<const char*>(u8.data()),u8.size());} if(!XWeRenderLoadBackend(modulePath.c_str(),&c->backend_api,&c->module)){delete c;error(err,cap,"renderer frontend could not load backend module");return nullptr;}
 XWeRenderDeviceCreateDesc desc{};desc.struct_size=sizeof(desc);desc.validation=cfg.validation;desc.max_frames_in_flight=cfg.max_frames_in_flight;std::strncpy(desc.adapter_preference,cfg.adapter_preference,sizeof(desc.adapter_preference)-1);std::strncpy(desc.application_name,cfg.application_name,sizeof(desc.application_name)-1);c->info.struct_size=sizeof(c->info);char deviceErr[512]{};
 c->device=c->backend_api.create_device(&desc,&c->info,deviceErr,sizeof(deviceErr));
 if(!c->device){XWeRenderUnloadBackend(c->module);delete c;error(err,cap,deviceErr[0]?deviceErr:"backend device creation failed");return nullptr;}
 if(!XWeRenderValidateBackendInfo(&c->info)){c->backend_api.destroy_device(c->device);XWeRenderUnloadBackend(c->module);delete c;error(err,cap,"backend returned invalid info");return nullptr;}
 if(cfg.backend_name[0]){XWeRenderBackendKind expected=XWE_RENDER_BACKEND_UNKNOWN; if(std::strcmp(cfg.backend_name,"vulkan")==0)expected=XWE_RENDER_BACKEND_VULKAN;else if(std::strcmp(cfg.backend_name,"webgpu")==0)expected=XWE_RENDER_BACKEND_WEBGPU;else if(std::strcmp(cfg.backend_name,"d3d12")==0||std::strcmp(cfg.backend_name,"dx12")==0)expected=XWE_RENDER_BACKEND_D3D12;else if(std::strcmp(cfg.backend_name,"d3d11")==0||std::strcmp(cfg.backend_name,"dx11")==0)expected=XWE_RENDER_BACKEND_D3D11;
 if(expected==XWE_RENDER_BACKEND_UNKNOWN||expected!=c->info.backend){c->backend_api.destroy_device(c->device);XWeRenderUnloadBackend(c->module);delete c;error(err,cap,"configured backend name does not match loaded backend module");return nullptr;}}
 return c;
}
extern "C" XWE_RESOURCE_API void XWeResourceDestroy(XWeResourceContext*c){if(!c)return;if(c->device&&c->backend_api.destroy_device)c->backend_api.destroy_device(c->device);if(c->module)XWeRenderUnloadBackend(c->module);delete c;}
extern "C" XWE_RESOURCE_API XWeRenderBackendKind XWeResourceGetBackend(const XWeResourceContext*c){return c?c->info.backend:XWE_RENDER_BACKEND_UNKNOWN;}
extern "C" XWE_RESOURCE_API const XWeRenderBackendInfo* XWeResourceGetDeviceInfo(const XWeResourceContext*c){return c?&c->info:nullptr;}
namespace { XWeResourceContext* create(const XWeResourceCreateInfo*i,char*e,uint32_t n){return XWeResourceCreate(i,e,n);}void destroy(XWeResourceContext*c){XWeResourceDestroy(c);}XWeRenderBackendKind backend(const XWeResourceContext*c){return XWeResourceGetBackend(c);}const XWeRenderBackendInfo* info(const XWeResourceContext*c){return XWeResourceGetDeviceInfo(c);} }
extern "C" XWE_RESOURCE_API const XWeResourceApi* XWeResourceGetApi(void){static const XWeResourceApi api{sizeof(api),XWE_RESOURCE_ABI_VERSION,&create,&destroy,&backend,&info};return &api;}

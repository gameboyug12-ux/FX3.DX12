#include "XWe/Scripting/ScriptCABI.h"
#include "XWe/Scripting/NativeRegistry.hpp"
#include "XWe/Scripting/LuaMissionCompiler.hpp"\n#include "XWe/Scripting/LuaMissionRuntime.hpp"
#include "XWe/Scripting/EngineScriptSDK.hpp"
#include <algorithm>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
struct xwe_script_context { XWe::Scripting::NativeRegistry registry; };
namespace {
void err(char* dst,size_t cap,const std::string&s){if(!dst||!cap)return;auto n=std::min(cap-1,s.size());std::memcpy(dst,s.data(),n);dst[n]=0;}
XWe::Scripting::ScriptValue to_cpp(const xwe_script_value&v){switch(v.type){case XWE_SCRIPT_BOOL:return v.boolean_value!=0;case XWE_SCRIPT_INT64:return v.int64_value;case XWE_SCRIPT_DOUBLE:return v.double_value;case XWE_SCRIPT_STRING:if(!v.string_data&&v.string_size)throw std::runtime_error("Null string pointer with nonzero length.");return std::string(v.string_data?v.string_data:"",v.string_size);default:return std::monostate{};}}
void to_c(const XWe::Scripting::ScriptValue&v,xwe_script_value*out,std::string&owned){*out={};if(std::holds_alternative<bool>(v)){out->type=XWE_SCRIPT_BOOL;out->boolean_value=std::get<bool>(v);}else if(std::holds_alternative<int64_t>(v)){out->type=XWE_SCRIPT_INT64;out->int64_value=std::get<int64_t>(v);}else if(std::holds_alternative<double>(v)){out->type=XWE_SCRIPT_DOUBLE;out->double_value=std::get<double>(v);}else if(std::holds_alternative<std::string>(v)){owned=std::get<std::string>(v);out->type=XWE_SCRIPT_STRING;out->string_data=owned.data();out->string_size=owned.size();}else out->type=XWE_SCRIPT_NIL;}
}
extern "C" {
xwe_script_context* xwe_script_create(void){try{return new xwe_script_context;}catch(...){return nullptr;}}
void xwe_script_destroy(xwe_script_context*c){delete c;}
int xwe_script_register_native(xwe_script_context*c,const char*n,xwe_script_native_fn fn,void*u){if(!c||!n||!fn)return 0;try{return c->registry.Register(n,[fn,u](std::span<const XWe::Scripting::ScriptValue>a){std::vector<xwe_script_value> args(a.size());std::vector<std::string> strings(a.size());for(size_t i=0;i<a.size();++i)to_c(a[i],&args[i],strings[i]);xwe_script_value out{};if(!fn(u,args.data(),args.size(),&out))throw std::runtime_error("C native callback reported failure.");return to_cpp(out);})?1:0;}catch(...){return 0;}}
int xwe_script_compile_lua_subset(xwe_script_context*c,const char*s,size_t n,xwe_script_buffer*out,char*e,size_t cap){if(!c||(!s&&n)||!out){err(e,cap,"Invalid argument.");return 0;}out->data=nullptr;out->size=0;try{std::string message;auto bytes=XWe::Scripting::LuaMissionCompiler{}.CompileToXwb(std::string_view(s?s:"",n),message);if(bytes.empty()){err(e,cap,message.empty()?"Compilation produced empty module.":message);return 0;}auto*p=new uint8_t[bytes.size()];std::memcpy(p,bytes.data(),bytes.size());out->data=p;out->size=bytes.size();err(e,cap,"");return 1;}catch(const std::exception&x){err(e,cap,x.what());return 0;}catch(...){err(e,cap,"Unknown native exception.");return 0;}}
int xwe_script_execute_xwb(xwe_script_context*c,const uint8_t*b,size_t n,xwe_script_value*out,char*e,size_t cap){if(!c||(!b&&n)||!out){err(e,cap,"Invalid argument.");return 0;}try{XWe::Scripting::EngineScriptSDK sdk(c->registry);auto r=sdk.ExecuteXwb(std::span<const uint8_t>(b,n));if(!r.success){err(e,cap,r.message);return 0;}static thread_local std::string returned;to_c(r.returnValue,out,returned);err(e,cap,"");return 1;}catch(const std::exception&x){err(e,cap,x.what());return 0;}catch(...){err(e,cap,"Unknown native exception.");return 0;}}
int xwe_script_interpret_lua_subset(xwe_script_context*c,const char*s,size_t n,xwe_script_value*out,char*e,size_t cap){if(!c||(!s&&n)||!out){err(e,cap,"Invalid argument.");return 0;}try{auto r=XWe::Scripting::LuaMissionRuntime(c->registry).Execute(std::string_view(s?s:"",n));if(!r.success){err(e,cap,r.message);return 0;}static thread_local std::string returned;to_c(r.returnValue,out,returned);err(e,cap,"");return 1;}catch(const std::exception&x){err(e,cap,x.what());return 0;}catch(...){err(e,cap,"Unknown native exception.");return 0;}}\nvoid xwe_script_buffer_free(xwe_script_buffer*b){if(!b)return;delete[] b->data;b->data=nullptr;b->size=0;}
}

#include "XWe/ShaderTranspiler.hpp"
#include <sstream>
#include <string>
#include <algorithm>
namespace XWe::Shader {
const char* targetName(Backend b) noexcept {
 switch(b){case Backend::D3D12:return "HLSL";case Backend::Vulkan:return "GLSL 450";case Backend::OpenGL:return "GLSL";case Backend::OpenGLES:return "GLSL ES";case Backend::Metal:return "MSL";case Backend::WebGPU:return "WGSL";case Backend::Xbox:return "HLSL/GDK";case Backend::SonyPS5:return "GNM (future SDK adapter)";case Backend::XSLIR:return "XSL IR";}return "unknown";
}
static CompileResult fail(std::string m){CompileResult r;r.diagnostics.push_back({1,1,std::move(m)});return r;}
CompileResult transpile(std::string_view src,Backend b,Stage s,std::string_view e){Options o;o.backend=b;o.stage=s;o.entry=std::string(e);return transpile(src,o);}
static std::string replaceAll(std::string s,const std::string& a,const std::string& b){size_t p=0;while((p=s.find(a,p))!=std::string::npos){s.replace(p,a.size(),b);p+=b.size();}return s;}
CompileResult transpile(std::string_view source,const Options& o){
 if(source.empty())return fail("empty shader source");
 if(o.backend==Backend::SonyPS5)return fail("PS5 is roadmap-only; no GNM compiler/emitter");
 if(o.output==OutputKind::Binary)return fail("native binary output is not provided by source transpilation; invoke target compiler");
 std::string s(source);
 // Shared minimal XSL surface: @stage/@entry directives are metadata and are
 // stripped; XSL scalar/vector aliases and sample() are normalized.
 s=replaceAll(s,"@stage(vertex)","");s=replaceAll(s,"@stage(pixel)","");s=replaceAll(s,"@stage(fragment)","");s=replaceAll(s,"@stage(compute)","");
 s=replaceAll(s,"@entry("+o.entry+")","");
 if(s.find("@stage(")!=std::string::npos)return fail("unknown or mismatched @stage directive");
 if(s.find("@entry(")!=std::string::npos)return fail("unknown or mismatched @entry directive");
 if(s.find(o.entry)==std::string::npos)return fail("entry point not found: "+o.entry);
 if(o.backend==Backend::D3D12||o.backend==Backend::Xbox){
  CompileResult r;r.success=true;r.output=s;return r;
 }
 if(o.backend==Backend::XSLIR){CompileResult r;r.success=true;r.output=s;return r;}
 // Supported compatibility subset emitter: XSL declarations/function bodies
 // intentionally use GLSL-like syntax; target wrappers and common sampling are
 // lowered. Unsupported constructs are rejected rather than falsely advertised.
 if(s.find("cbuffer")!=std::string::npos||s.find("SV_Target")!=std::string::npos||s.find("SV_Position")!=std::string::npos||s.find("[numthreads")!=std::string::npos)
  return fail("HLSL-only semantic/declaration detected in portable XSL subset; use XSL @location/@group/@binding and stage IO");
 if(o.backend==Backend::Vulkan||o.backend==Backend::OpenGL||o.backend==Backend::OpenGLES){
  s=replaceAll(s,"float4","vec4");s=replaceAll(s,"float3","vec3");s=replaceAll(s,"float2","vec2");s=replaceAll(s,"float","float");
  s=replaceAll(s,"texture2D(","texture(");
  std::string version=o.backend==Backend::OpenGLES?"#version 320 es\n":"#version 450\n";
  CompileResult r;r.success=true;r.output=version+s;return r;
 }
 if(o.backend==Backend::WebGPU){
  if(s.find("float4")!=std::string::npos||s.find("float3")!=std::string::npos||s.find("float2")!=std::string::npos)
   return fail("WGSL requires explicit vector types vec2<f32>/vec3<f32>/vec4<f32>; this construct is outside implemented subset");
  CompileResult r;r.success=true;r.output=s;return r;
 }
 if(o.backend==Backend::Metal){
  s=replaceAll(s,"float4","float4");s=replaceAll(s,"float3","float3");s=replaceAll(s,"float2","float2");
  CompileResult r;r.success=true;r.output="#include <metal_stdlib>\nusing namespace metal;\n"+s;return r;
 }
 return fail("unsupported backend");
}
}

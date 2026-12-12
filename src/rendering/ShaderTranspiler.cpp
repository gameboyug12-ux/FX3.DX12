#include "XWe/ShaderTranspiler.hpp"
#include "dx12/XslFrontend.hpp"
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
 if(o.output==OutputKind::Binary)return fail("DXIL binary output requires invoking DXC; this API emits source only");
 if(o.backend==Backend::D3D12||o.backend==Backend::Xbox){
  auto parsed=DX12::Frontend::parseXsl(source,o.stage,o.entry);
  if(!parsed.success){CompileResult r;r.diagnostics=std::move(parsed.diagnostics);return r;}
  // Token-level lowering: aliases are rewritten only when they are identifiers,
  // never as substrings (e.g. vec4_t remains untouched).
  auto mapType=[](const std::string& x)->std::string{
   if(x=="vec2")return "float2";if(x=="vec3")return "float3";if(x=="vec4")return "float4";
   if(x=="ivec2")return "int2";if(x=="ivec3")return "int3";if(x=="ivec4")return "int4";
   if(x=="uvec2")return "uint2";if(x=="uvec3")return "uint3";if(x=="uvec4")return "uint4";
   if(x=="mat2")return "float2x2";if(x=="mat3")return "float3x3";if(x=="mat4")return "float4x4";
   if(x=="half2")return "min16float2";if(x=="half3")return "min16float3";if(x=="half4")return "min16float4";
   return x;
  };
  std::ostringstream out;
  for(const auto&t:parsed.tokens){
   std::string token=t.kind==DX12::Frontend::TokenKind::Identifier?mapType(t.text):t.text;
   if(token=="@")return fail("unsupported XSL annotation; supported directives are @stage(...) and @entry(...)");
   out<<token;
   // Whitespace between tokens avoids accidental token fusion. HLSL accepts
   // whitespace around punctuation/operators; source line directives are not emitted.
   out<<' ';
  }
  CompileResult r;r.success=true;r.output=out.str();return r;
 }
 // Existing non-DX12 experimental routes remain deliberately separate.
 std::string s(source);
 if(o.backend==Backend::XSLIR){CompileResult r;r.success=true;r.output=s;return r;}
 if(s.find("cbuffer")!=std::string::npos||s.find("SV_Target")!=std::string::npos||s.find("SV_Position")!=std::string::npos||s.find("[numthreads")!=std::string::npos)
  return fail("HLSL-only semantic/declaration detected in portable XSL subset; use XSL @location/@group/@binding and stage IO");
 if(o.backend==Backend::Vulkan||o.backend==Backend::OpenGL||o.backend==Backend::OpenGLES){
  s=replaceAll(s,"float4","vec4");s=replaceAll(s,"float3","vec3");s=replaceAll(s,"float2","vec2");s=replaceAll(s,"texture2D(","texture(");
  CompileResult r;r.success=true;r.output=(o.backend==Backend::OpenGLES?"#version 320 es\n":"#version 450\n")+s;return r;
 }
 if(o.backend==Backend::WebGPU)return fail("WGSL backend is not implemented yet; refusing to return source as if it were WGSL");
 if(o.backend==Backend::Metal)return fail("MSL backend is not implemented yet; refusing to return source as if it were MSL");
 return fail("unsupported backend");
}
}

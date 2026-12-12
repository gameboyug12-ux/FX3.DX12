#include "XWe/ShaderTranspiler.hpp"
#include <sstream>
#include <string>
namespace XWe::Shader {
const char* targetName(Backend b) noexcept {
 switch(b){
 case Backend::D3D12:return "HLSL/DXIL";
 case Backend::Vulkan:return "GLSL 450 or SPIR-V";
 case Backend::OpenGL:return "GLSL";
 case Backend::OpenGLES:return "GLSL ES";
 case Backend::Metal:return "MSL";
 case Backend::WebGPU:return "WGSL";
 case Backend::Xbox:return "HLSL/DXIL (GDK)";
 case Backend::SonyPS5:return "GNM (SDK-only future adapter)";
 case Backend::XSLIR:return "XSL IR";
 } return "unknown";
}
static CompileResult fail(std::string m){CompileResult r;r.diagnostics.push_back({1,1,std::move(m)});return r;}
CompileResult transpile(std::string_view src,Backend backend,Stage stage,std::string_view entry){
 Options o;o.backend=backend;o.stage=stage;o.entry=std::string(entry);return transpile(src,o);
}
CompileResult transpile(std::string_view src,const Options& o){
 if(src.empty())return fail("empty XSL source");
 if(o.backend==Backend::SonyPS5)return fail("PS5 GNM target is a declared future target only; proprietary Sony SDK adapter is not implemented");
 if(o.output==OutputKind::Binary)return fail("binary output requires the target native compiler toolchain; transpile() emits source only");
 if(o.backend==Backend::D3D12||o.backend==Backend::Xbox){
  std::istringstream in{std::string(src)};std::string line,out;unsigned n=0;
  const char* stage=o.stage==Stage::Vertex?"vertex":o.stage==Stage::Pixel?"pixel":"compute";
  while(std::getline(in,line)){++n;auto p=line.find_first_not_of(" \t\r");
   if(p!=std::string::npos&&line.compare(p,7,"@stage(")==0){auto e=line.find(')',p+7);if(e==std::string::npos||line.substr(p+7,e-p-7)!=stage)return fail("invalid or mismatched @stage at line "+std::to_string(n));continue;}
   if(p!=std::string::npos&&line.compare(p,7,"@entry(")==0){auto e=line.find(')',p+7);if(e==std::string::npos||line.substr(p+7,e-p-7)!=o.entry)return fail("invalid or mismatched @entry at line "+std::to_string(n));continue;}
   out+=line+"\n";
  }
  if(out.find(o.entry)==std::string::npos)return fail("entry point not found: "+o.entry);
  CompileResult r;r.success=true;r.output=std::move(out);return r;
 }
 // Portable source lowering currently accepts only an explicitly marked,
 // deliberately small XSL compatibility subset. We refuse to pass HLSL through
 // as if it were valid GLSL/WGSL/MSL.
 return fail(std::string("target emitter for ")+targetName(o.backend)+" is not implemented yet; no source passthrough performed");
}
}

#include "XWe/ShaderTranspiler.hpp"
#include <cctype>
#include <sstream>
namespace XWe::Shader {
const char* targetName(Backend b) noexcept {
 switch(b){case Backend::D3D12:return "hlsl";case Backend::Vulkan:return "glsl";case Backend::Metal:return "msl";case Backend::WebGPU:return "wgsl";} return "unknown";
}
CompileResult transpile(std::string_view src,Backend backend,Stage stage,std::string_view entry){
 CompileResult r; if(src.empty()){r.diagnostics.push_back({1,1,"empty shader source"});return r;}
 // v1 is deliberately a strict validation/pass-through front end. Backend code
 // generation is only claimed for canonical HLSL input on D3D12; other targets
 // require an external compiler bridge until the XSL AST/codegen lands.
 if(backend!=Backend::D3D12){
  r.diagnostics.push_back({1,1,std::string("XSL v1 backend lowering for ")+targetName(backend)+" is not implemented; refusing unsafe source passthrough"});
  return r;
 }
 if(stage==Stage::Compute && src.find("[numthreads") == std::string_view::npos){
  r.diagnostics.push_back({1,1,"compute entry must declare [numthreads(x,y,z)]"});return r;
 }
 if(src.find(entry)==std::string_view::npos){
  r.diagnostics.push_back({1,1,"requested entry point was not found"});return r;
 }
 // D3D12 consumes DXIL compiled by DXC. The transpiler returns source; it does
 // not pretend to compile bytecode or validate HLSL semantics.
 r.output.assign(src); r.success=true; return r;
}
}

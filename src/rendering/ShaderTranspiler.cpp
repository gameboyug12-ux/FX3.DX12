#include "XWe/ShaderTranspiler.hpp"
#include <sstream>
namespace XWe::Shader {
const char* targetName(Backend b) noexcept {
 switch(b){case Backend::D3D12:return "hlsl";case Backend::Vulkan:return "glsl";case Backend::Metal:return "msl";case Backend::WebGPU:return "wgsl";} return "unknown";
}
CompileResult transpile(std::string_view src,Backend backend,Stage stage,std::string_view entry){
 CompileResult r; if(src.empty()){r.diagnostics.push_back({1,1,"empty shader source"});return r;}
 if(backend!=Backend::D3D12){
  r.diagnostics.push_back({1,1,std::string("XSL v0.1 lowering to ")+targetName(backend)+" is not implemented; refusing unsafe source passthrough"});
  return r;
 }
 const char* expected=stage==Stage::Vertex?"vertex":stage==Stage::Pixel?"pixel":"compute";
 std::istringstream in{std::string(src)}; std::string line,output; unsigned lineNo=0;
 while(std::getline(in,line)){++lineNo;
  auto first=line.find_first_not_of(" \t\r");
  if(first!=std::string::npos && line.compare(first,7,"@stage(")==0){
   auto close=line.find(')',first+7);
   if(close==std::string::npos){r.diagnostics.push_back({lineNo,unsigned(first+1),"malformed @stage directive"});return r;}
   auto declared=line.substr(first+7,close-first-7);
   if(declared!=expected){r.diagnostics.push_back({lineNo,unsigned(first+1),"@stage does not match requested compilation stage"});return r;}
   continue;
  }
  if(first!=std::string::npos && line.compare(first,7,"@entry(")==0){
   auto close=line.find(')',first+7);
   if(close==std::string::npos){r.diagnostics.push_back({lineNo,unsigned(first+1),"malformed @entry directive"});return r;}
   if(line.substr(first+7,close-first-7)!=entry){r.diagnostics.push_back({lineNo,unsigned(first+1),"@entry directive differs from requested entry point"});return r;}
   continue;
  }
  output+=line; output+='\n';
 }
 if(stage==Stage::Compute && output.find("[numthreads")==std::string::npos){
  r.diagnostics.push_back({1,1,"compute entry must declare [numthreads(x,y,z)]"});return r;
 }
 if(output.find(entry)==std::string::npos){r.diagnostics.push_back({1,1,"requested entry point was not found"});return r;}
 // XSL v0.1 is a directive-stripping HLSL bridge, not a full AST transpiler.
 // DXC performs native HLSL parsing/type-checking and emits DXIL downstream.
 r.output=std::move(output); r.success=true; return r;
}
}

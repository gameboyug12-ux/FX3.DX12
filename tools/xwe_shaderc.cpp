#include "XWe/ShaderTranspiler.hpp"
#include <fstream>\n#include <cstdlib>
#include <iostream>
#include <iterator>
#include <string>

int main(int argc,char** argv){
 if(argc<3){
  std::cerr<<"Usage: xwe-shaderc <input.xsl> <output.hlsl> [--language xsl|hlsl] [--stage vertex|pixel|compute] [--entry name] [--compile-dxil] [--dxc path]\n";
  return 2;
 }
 bool compileDxil=false;\n std::string dxcPath=\"dxc\";\n XWe::Shader::Options options;
 options.backend=XWe::Shader::Backend::D3D12;
 options.output=XWe::Shader::OutputKind::Source;
 for(int i=3;i<argc;++i){
  const std::string arg=argv[i];
  if(arg=="--compile-dxil"){compileDxil=true;continue;}\n  else if(arg=="--dxc"&&i+1<argc){dxcPath=argv[++i];continue;}\n  else if(arg=="--language"&&i+1<argc){\n   const std::string language=argv[++i];\n   if(language=="xsl")options.language=XWe::Shader::InputLanguage::XSL;\n   else if(language=="hlsl")options.language=XWe::Shader::InputLanguage::HLSL;\n   else {std::cerr<<"Unsupported language: "<<language<<"\\n";return 2;}\n  }else if(arg=="--stage"&&i+1<argc){
   const std::string stage=argv[++i];
   if(stage=="vertex")options.stage=XWe::Shader::Stage::Vertex;
   else if(stage=="pixel")options.stage=XWe::Shader::Stage::Pixel;
   else if(stage=="compute")options.stage=XWe::Shader::Stage::Compute;
   else {std::cerr<<"Unsupported stage: "<<stage<<"\n";return 2;}
  }else if(arg=="--entry"&&i+1<argc)options.entry=argv[++i];
  else {std::cerr<<"Unknown/incomplete option: "<<arg<<"\n";return 2;}
 }
 if(compileDxil){
  if(options.language!=XWe::Shader::InputLanguage::HLSL){
   std::cerr<<"--compile-dxil currently requires --language hlsl (XSL lowering is source-only).\\n";return 2;
  }
  const char* profile=options.stage==XWe::Shader::Stage::Vertex?"vs_6_6":options.stage==XWe::Shader::Stage::Pixel?"ps_6_6":"cs_6_6";
  auto quote=[](const std::string& value){
#ifdef _WIN32
   std::string q="\\\"";for(char ch:value){if(ch=='\\\"')q+="\\\\\\\"";else q+=ch;}q+="\\\"";return q;
#else
   std::string q="'";for(char ch:value){if(ch=='\\\'')q+="\\\'";else q+=ch;}q+="'";return q;
#endif
  };
  const std::string command=quote(dxcPath)+" -E "+quote(options.entry)+" -T "+profile+" -Fo "+quote(argv[2])+" "+quote(argv[1]);
  const int code=std::system(command.c_str());
  if(code!=0){std::cerr<<"DXC failed with exit code "<<code<<"\\n";return code?code:1;}
  return 0;
 }
 std::ifstream input(argv[1],std::ios::binary);
 if(!input){std::cerr<<"Cannot open input: "<<argv[1]<<"\n";return 1;}
 const std::string source((std::istreambuf_iterator<char>(input)),{});
 auto result=XWe::Shader::transpile(source,options);
 if(!result.success){
  for(const auto& d:result.diagnostics)std::cerr<<d.line<<":"<<d.column<<": "<<d.message<<"\n";
  return 1;
 }
 std::ofstream output(argv[2],std::ios::binary);
 if(!output){std::cerr<<"Cannot open output: "<<argv[2]<<"\n";return 1;}
 output<<result.output;
 if(!output){std::cerr<<"Failed writing HLSL output.\n";return 1;}
 return 0;
}

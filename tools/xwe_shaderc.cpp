#include "XWe/ShaderTranspiler.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main(int argc,char** argv){
 if(argc<3){
  std::cerr<<"Usage: xwe-shaderc <input.xsl> <output.hlsl> [--language xsl|hlsl] [--stage vertex|pixel|compute] [--entry name]\n";
  return 2;
 }
 XWe::Shader::Options options;
 options.backend=XWe::Shader::Backend::D3D12;
 options.output=XWe::Shader::OutputKind::Source;
 for(int i=3;i<argc;++i){
  const std::string arg=argv[i];
  if(arg=="--language"&&i+1<argc){\n   const std::string language=argv[++i];\n   if(language=="xsl")options.language=XWe::Shader::InputLanguage::XSL;\n   else if(language=="hlsl")options.language=XWe::Shader::InputLanguage::HLSL;\n   else {std::cerr<<"Unsupported language: "<<language<<"\\n";return 2;}\n  }else if(arg=="--stage"&&i+1<argc){
   const std::string stage=argv[++i];
   if(stage=="vertex")options.stage=XWe::Shader::Stage::Vertex;
   else if(stage=="pixel")options.stage=XWe::Shader::Stage::Pixel;
   else if(stage=="compute")options.stage=XWe::Shader::Stage::Compute;
   else {std::cerr<<"Unsupported stage: "<<stage<<"\n";return 2;}
  }else if(arg=="--entry"&&i+1<argc)options.entry=argv[++i];
  else {std::cerr<<"Unknown/incomplete option: "<<arg<<"\n";return 2;}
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

#include "xwe/gameplay/ArmorMetaLoader.h"
#include <fstream>
#include <iterator>
#include <regex>
#include <string>
namespace xwe::gameplay {
namespace {
bool readAttr(const std::string& text,const std::string& name,std::string& value) {
 std::regex re(name+"\\s*=\\s*\\\"([^\\\"]*)\\\"");
 std::smatch m; if(!std::regex_search(text,m,re)) return false; value=m[1].str(); return true;
}
bool parseVec(const std::string& text,float out[3]) {
 std::regex re("[+-]?(?:[0-9]+(?:\\.[0-9]*)?|\\.[0-9]+)(?:[eE][+-]?[0-9]+)?");
 std::sregex_iterator it(text.begin(),text.end(),re), end; int n=0;
 for(;it!=end&&n<3;++it) { try { out[n++]=std::stof(it->str()); } catch(...) { return false; } }
 return n==3;
}
}
bool ArmorMetaLoader::ParseFile(const std::filesystem::path& file,std::vector<ArmorMetaDefinition>& out,std::string* error) const {
 std::ifstream in(file); if(!in){if(error)*error="cannot open "+file.string();return false;}
 std::string text((std::istreambuf_iterator<char>(in)),{});
 if(text.find("<armor>")==std::string::npos||text.find("</armor>")==std::string::npos){if(error)*error="expected <armor> root";return false;}
 std::vector<ArmorMetaDefinition> result;
 std::regex objRe("<obj\\s*([^>]*)>([\\s\\S]*?)</obj>");
 for(std::sregex_iterator oi(text.begin(),text.end(),objRe),oe;oi!=oe;++oi){
  ArmorMetaDefinition d; const std::string attrs=(*oi)[1], body=(*oi)[2]; std::string id;
  if(!readAttr(attrs,"%xmlname",d.name)||!readAttr(attrs,"%xmlid",id)){if(error)*error="<obj> requires %xmlname and %xmlid";return false;}
  try{d.xmlId=std::stoi(id);}catch(...){if(error)*error="invalid %xmlid";return false;}
  std::smatch cfgMatch; std::regex cfgRe("<cfg\\.%count\\s*=\\s*([0-9]+)([^>]*)>");
  if(!std::regex_search(body,cfgMatch,cfgRe)){if(error)*error="missing cfg.%count in "+d.name;return false;}
  try{d.partCount=std::stoi(cfgMatch[1]);}catch(...){if(error)*error="invalid part count";return false;}
  if(d.partCount<1||d.partCount>64){if(error)*error="part count out of range (1..64)";return false;}
  const std::string cfg=cfgMatch[2];
  for(int n=1;n<=d.partCount;++n){
   ArmorMetaPart part; std::string pos; const std::string posKey="pos"+std::to_string(n);
   if(readAttr(cfg,posKey,pos)&&!parseVec(pos,part.position)){if(error)*error="invalid "+posKey;return false;}
   const std::string pathKey="path"+(n==1?std::string{}:std::to_string(n));
   std::string path; std::regex pathRe("<"+pathKey+"\\s*=\\s*\\\"([^\\\"]+)\\\"\\s*>");
   std::smatch pm;if(!std::regex_search(body,pm,pathRe)){if(error)*error="missing "+pathKey+" in "+d.name;return false;}
   part.modelPath=pm[1].str();d.parts.push_back(std::move(part));
  }
  std::smatch level;if(std::regex_search(body,level,std::regex("<lvl\\s*=\\s*([0-9]+)\\s*>"))){try{size_t consumed=0;d.level=std::stoi(level[1].str(),&consumed);if(consumed!=level[1].str().size()||d.level<1||d.level>6){if(error)*error="armor level must be 1..6";return false;}}catch(...){if(error)*error="invalid armor level";return false;}}
  d.vest=std::regex_search(body,std::regex("vest\\s*=\\s*true"));
  d.allAccess=std::regex_search(body,std::regex("%ac\\s*=\\s*ALL"));
  result.push_back(std::move(d));
 }
 if(result.empty()){if(error)*error="no armor <obj> records";return false;}
 out=std::move(result);return true;
}
bool ArmorMetaLoader::LoadAndEquip(const ArmorMetaDefinition& d,void* player,const LoadModel& load,const AttachModel& attach,std::vector<ModelHandle>& attached,std::string* error) const {
 if(!player||!load||!attach){if(error)*error="player and model callbacks are required";return false;}
 for(const auto& part:d.parts){ModelHandle h{};std::string e;if(!load(part.modelPath,h,e)){if(error)*error=e;return false;}if(!attach(player,h,part.position,e)){if(error)*error=e;return false;}attached.push_back(h);}
 return true;
}
void ArmorMetaLoader::Unequip(void* player,const DetachModel& detach,std::vector<ModelHandle>& attached) const {if(!player||!detach)return;for(auto h:attached)detach(player,h);attached.clear();}
}

#include "xwe/gameplay/ArmorMetaLoader.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <regex>
#include <sstream>
namespace xwe::gameplay { namespace {
std::string trim(std::string s){auto ws=[](unsigned char c){return std::isspace(c);};while(!s.empty()&&ws((unsigned char)s.front()))s.erase(s.begin());while(!s.empty()&&ws((unsigned char)s.back()))s.pop_back();return s;}
bool attr(const std::string&s,const std::string&name,std::string&out){std::regex re(name+R"(\s*=\s*"([^"]*)")");std::smatch m;if(!std::regex_search(s,m,re))return false;out=m[1].str();return true;}
bool vec3(const std::string&s,float v[3]){std::regex re(R"(([+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?))");std::sregex_iterator i(s.begin(),s.end(),re),e;int n=0;for(;i!=e&&n<3;++i)v[n++]=std::stof((*i)[1].str());return n==3;}
}
bool ArmorMetaLoader::ParseFile(const std::filesystem::path&file,std::vector<ArmorMetaDefinition>&out,std::string*error)const{
 std::ifstream in(file);if(!in){if(error)*error="cannot open armor meta: "+file.string();return false;}std::string text((std::istreambuf_iterator<char>(in)),{});if(text.find("<armor>")==std::string::npos||text.find("</armor>")==std::string::npos){if(error)*error="expected <armor> root";return false;}
 std::vector<ArmorMetaDefinition> parsed;std::regex objRe(R"(<obj\s*([^>]*)>([\s\S]*?)</obj>)");for(std::sregex_iterator it(text.begin(),text.end(),objRe),end;it!=end;++it){ArmorMetaDefinition d;std::string attrs=(*it)[1],body=(*it)[2],val;if(!attr(attrs,"%xmlname",d.name)||!attr(attrs,"%xmlid",val)){if(error)*error="each <obj> requires %xmlname and %xmlid";return false;}try{d.xmlId=std::stoi(val);}catch(...){if(error)*error="invalid %xmlid";return false;}
 std::smatch m;if(std::regex_search(body,m,std::regex(R"(<cfg\.%count\s*=\s*(\d+)([^>]*)>)"))){d.partCount=std::stoi(m[1]);std::string cfg=m[2];for(int n=1;n<=d.partCount;++n){ArmorMetaPart p;std::string posKey="pos"+std::to_string(n),pathKey="path"+(n==1?std::string{}:std::to_string(n)),pos;if(attr(cfg,posKey,pos)&&!vec3(pos,p.position)){if(error)*error="invalid "+posKey+" vector";return false;}std::regex pathRe("<"+pathKey+R"(\s*=\s*"([^"]+)"\s*>)");if(!std::regex_search(body,m,pathRe)){if(error)*error="missing "+pathKey+" for "+d.name;return false;}p.modelPath=m[1].str();parsed.push_back({});d.parts.push_back(std::move(p));}}
 else{if(error)*error="missing <cfg.%count> for "+d.name;return false;}
 if(std::regex_search(body,m,std::regex(R"(<lvl\s*=\s*(\d+)\s*>)")))d.level=std::stoi(m[1]);d.vest=body.find("vest\s*=\s*true")!=std::string::npos||body.find("vest=true")!=std::string::npos;d.allAccess=body.find("%ac = ALL")!=std::string::npos||body.find("%ac=ALL")!=std::string::npos;parsed.push_back(std::move(d));}
 if(parsed.empty()){if(error)*error="no <obj> armor entries found";return false;}out=std::move(parsed);return true;
}
bool ArmorMetaLoader::LoadAndEquip(const ArmorMetaDefinition&d,void*player,const LoadModel&load,const AttachModel&attach,std::vector<ModelHandle>&attached,std::string*error)const{if(!player||!load||!attach){if(error)*error="player/model callbacks are required";return false;}std::vector<ModelHandle> done;for(auto const&p:d.parts){ModelHandle h{};std::string e;if(!load(p.modelPath,h,e)){if(error)*error=e.empty()?"OBJ/model load failed: "+p.modelPath.string():e;return false;}if(!attach(player,h,p.position,e)){if(error)*error=e.empty()?"player attachment failed":e;return false;}done.push_back(h);}attached.insert(attached.end(),done.begin(),done.end());return true;}
void ArmorMetaLoader::Unequip(void*player,const DetachModel&detach,std::vector<ModelHandle>&attached)const{if(!player||!detach)return;for(auto h:attached)detach(player,h);attached.clear();}
}

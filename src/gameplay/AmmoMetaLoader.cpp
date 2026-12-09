#include "xwe/gameplay/AmmoMetaLoader.h"
#include <fstream>
#include <iterator>
#include <regex>
namespace xwe::gameplay { namespace {
bool attr(const std::string&s,const std::string&key,std::string&v){std::regex re(key+"\\s*=\\s*\"([^\"]*)\"");std::smatch m;if(!std::regex_search(s,m,re))return false;v=m[1].str();return true;}
bool intAttr(const std::string&s,const std::string&key,int&v){std::regex re(key+"\\s*=\\s*([0-9]+)");std::smatch m;if(!std::regex_search(s,m,re))return false;try{v=std::stoi(m[1]);return true;}catch(...){return false;}}
}
bool AmmoMetaLoader::ParseFile(const std::filesystem::path&file,std::vector<AmmoCaliberDefinition>&out,std::string*error)const{
 std::ifstream in(file);if(!in){if(error)*error="cannot open "+file.string();return false;}std::string text((std::istreambuf_iterator<char>(in)),{});
 if(text.find("<ammo>")==std::string::npos||text.find("</ammo>")==std::string::npos){if(error)*error="expected <ammo> root";return false;}
 std::vector<AmmoCaliberDefinition> result;std::regex calRe("<caliber\\.([^>]*)>([\\s\\S]*?)</caliber>");
 for(std::sregex_iterator ci(text.begin(),text.end(),calRe),ce;ci!=ce;++ci){AmmoCaliberDefinition d;std::string attrs=(*ci)[1],body=(*ci)[2];
 if(!attr(attrs,"name",d.name)||!intAttr(attrs,"id",d.id)){if(error)*error="caliber requires name and id";return false;}
 std::smatch cfg;std::regex cfgRe("<model\\.cfg\\s+count\\s*=\\s*([0-9]+)\\s*,\\s*format\\s*=\\s*([A-Za-z0-9_]+)\\s*>");if(!std::regex_search(body,cfg,cfgRe)){if(error)*error="missing model.cfg in caliber "+d.name;return false;}
 try{d.modelCount=std::stoi(cfg[1]);}catch(...){if(error)*error="invalid model count";return false;}d.format=cfg[2];if(d.modelCount<1||d.modelCount>64){if(error)*error="model count out of range";return false;}
 std::smatch paths;std::regex pathsRe("<\\.paths\\s*=\\s*\\{([\\s\\S]*?)\\}>");if(!std::regex_search(body,paths,pathsRe)){if(error)*error="missing .paths block in "+d.name;return false;}std::string pb=paths[1];
 std::regex entryRe("<\\s*\"([^\"]+)\"\\s*,\\s*name\\s*=\\s*([A-Za-z0-9_]+)\\s*>");for(std::sregex_iterator pi(pb.begin(),pb.end(),entryRe),pe;pi!=pe;++pi)d.models.push_back({(*pi)[1].str(),(*pi)[2].str()});
 if(static_cast<int>(d.models.size())!=d.modelCount){if(error)*error="model count does not match paths for "+d.name;return false;}
 std::smatch names;std::regex namesRe("<names>([\\s\\S]*?)</names>");if(!std::regex_search(body,names,namesRe)){if(error)*error="missing <names> in "+d.name;return false;}std::string nb=names[1];
 std::regex variantRe("<name\\s*=\\s*\"([^\"]+)\"\\s+lvl\\s*=\\s*([0-9]+)\\s*>");for(std::sregex_iterator ni(nb.begin(),nb.end(),variantRe),ne;ni!=ne;++ni){int level=0;try{level=std::stoi((*ni)[2]);}catch(...){if(error)*error="invalid ammo level";return false;}d.variants.push_back({(*ni)[1].str(),level});}
 if(d.variants.empty()){if(error)*error="no ammo variants for "+d.name;return false;}result.push_back(std::move(d));}
 if(result.empty()){if(error)*error="no <caliber.> records found";return false;}out=std::move(result);return true;
}
}

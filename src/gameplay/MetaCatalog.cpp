#include "xwe/gameplay/MetaCatalog.h"
#include <cctype>
#include <fstream>
#include <iterator>
#include <sstream>
#include <cmath>
#include <utility>
namespace xwe::gameplay { namespace {
std::string trim(std::string s){auto ws=[](unsigned char c){return std::isspace(c);};while(!s.empty()&&ws((unsigned char)s.front()))s.erase(s.begin());while(!s.empty()&&ws((unsigned char)s.back()))s.pop_back();return s;}
bool num(const MetaRecord&r,const char*k,float&v){auto i=r.fields.find(k);if(i==r.fields.end())return true;try{size_t n=0;float x=std::stof(i->second,&n);if(n!=i->second.size()||!std::isfinite(x))return false;v=x;return true;}catch(...){return false;}}
bool keyValue(const std::map<std::string,std::string>&m,const char*k,std::string&v){auto i=m.find(k);if(i==m.end())return false;v=i->second;return true;}
std::string key(const std::string&kind,const std::string&id){return kind+":"+id;}
}
bool MetaCatalog::LoadDirectory(const std::filesystem::path&root,std::string*error){
 if(!std::filesystem::exists(root)){if(error)*error="meta directory does not exist";return false;}
 std::map<std::string,MetaRecord,std::less<>> next;
 try{for(auto const&e:std::filesystem::recursive_directory_iterator(root)){if(!e.is_regular_file()||e.path().extension()!=".meta")continue;
 std::ifstream in(e.path());if(!in){if(error)*error="cannot read "+e.path().string();return false;}
 MetaRecord rec;rec.source=e.path();std::string raw((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());auto first=raw.find_first_not_of(" \t\r\n");bool header=false;
 if(first!=std::string::npos&&raw[first]=='<'){
   auto root=raw.find("<meta",first),rootEnd=raw.find('>',root);
   if(root==std::string::npos||rootEnd==std::string::npos){if(error)*error="malformed XML meta root: "+e.path().string();return false;}
   auto rootTag=raw.substr(root,rootEnd-root+1);
   auto attr=[&](const std::string&name)->std::string{std::size_t p=0;while((p=rootTag.find(name,p))!=std::string::npos){if(p>0&&!std::isspace(static_cast<unsigned char>(rootTag[p-1]))&&rootTag[p-1]!='<'){p+=name.size();continue;}std::size_t q=p+name.size();while(q<rootTag.size()&&std::isspace(static_cast<unsigned char>(rootTag[q])))++q;if(q>=rootTag.size()||rootTag[q++]!='='){p+=name.size();continue;}while(q<rootTag.size()&&std::isspace(static_cast<unsigned char>(rootTag[q])))++q;if(q>=rootTag.size()||(rootTag[q]!=39&&rootTag[q]!=34))return {};char quote=rootTag[q++];auto close=rootTag.find(quote,q);return close==std::string::npos?std::string{}:rootTag.substr(q,close-q);}return {};};
   rec.kind=attr("kind");rec.id=attr("id");if(!rec.kind.empty())rec.fields["kind"]=rec.kind;if(!rec.id.empty())rec.fields["id"]=rec.id;header=true;
   auto pos=rootEnd+1;while(pos<raw.size()){auto open=raw.find('<',pos);if(open==std::string::npos)break;if(raw.compare(open,4,"<!--")==0){auto ce=raw.find("-->",open+4);if(ce==std::string::npos){if(error)*error="unterminated XML comment";return false;}pos=ce+3;continue;}if(raw.compare(open,7,"</meta>")==0)break;auto gt=raw.find('>',open);if(gt==std::string::npos){if(error)*error="malformed XML child tag";return false;}auto tag=trim(raw.substr(open+1,gt-open-1));if(tag.empty()||tag[0]=='?'||tag[0]=='!'){pos=gt+1;continue;}auto space=tag.find_first_of(" \t/");if(space!=std::string::npos)tag=tag.substr(0,space);auto close=raw.find("</"+tag+">",gt+1);if(close==std::string::npos){if(error)*error="missing XML close tag for "+tag;return false;}rec.fields[tag]=trim(raw.substr(gt+1,close-gt-1));pos=close+tag.size()+3;
   }
   if(rec.kind.empty()&&rec.fields.contains("kind"))rec.kind=rec.fields["kind"];if(rec.id.empty()&&rec.fields.contains("id"))rec.id=rec.fields["id"];
 }else{
   std::istringstream lines(raw);std::string line;int ln=0;
   while(std::getline(lines,line)){++ln;line=trim(line);if(line.empty()||line[0]=='#'||line[0]==';')continue;if(line=="[meta]"){header=true;continue;}auto pos=line.find('=');if(pos==std::string::npos){if(error)*error="expected key=value at "+e.path().string()+":"+std::to_string(ln);return false;}auto k=trim(line.substr(0,pos)),v=trim(line.substr(pos+1));if(k.empty()||v.empty()){if(error)*error="empty key/value at "+e.path().string()+":"+std::to_string(ln);return false;}rec.fields[k]=v;}
   if(rec.kind.empty()&&rec.fields.contains("kind"))rec.kind=rec.fields["kind"];if(rec.id.empty()&&rec.fields.contains("id"))rec.id=rec.fields["id"];
 }
 if(!header||!rec.fields.contains("kind")||!rec.fields.contains("id")){if(error)*error="required [meta], kind and id missing: "+e.path().string();return false;}
 rec.kind=rec.fields["kind"];rec.id=rec.fields["id"];if(rec.id.empty()){if(error)*error="meta id must not be empty";return false;}if(rec.kind!="armor"&&rec.kind!="ammo"&&rec.kind!="weapon"){if(error)*error="unsupported meta kind: "+rec.kind;return false;}
 auto k=key(rec.kind,rec.id);if(next.contains(k)){if(error)*error="duplicate meta id "+k;return false;}next.emplace(k,std::move(rec));
 }}catch(const std::exception&e){if(error)*error=e.what();return false;}
 records_.swap(next);return true;
}
const MetaRecord*MetaCatalog::Find(std::string_view kind,std::string_view id)const noexcept{auto i=records_.find(key(std::string(kind),std::string(id)));return i==records_.end()?nullptr:&i->second;}
std::vector<MetaRecord>MetaCatalog::List(std::string_view kind)const{std::vector<MetaRecord>v;for(auto const&[k,r]:records_){(void)k;if(kind.empty()||r.kind==kind)v.push_back(r);}return v;}
bool MetaCatalog::CreateArmor(const MetaRecord&r,ArmorConfig&c,std::string*e)const{
 if(r.kind!="armor"){if(e)*e="record is not armor";return false;}
 ArmorConfig parsed{};parsed.id=r.id;std::string slot,mat,q;
 if(!keyValue(r.fields,"slot",slot)){if(e)*e="armor slot missing";return false;}
 if(slot=="head")parsed.slot=ArmorSlot::Head;else if(slot=="torso")parsed.slot=ArmorSlot::Torso;else if(slot=="arms")parsed.slot=ArmorSlot::Arms;else if(slot=="legs")parsed.slot=ArmorSlot::Legs;else{if(e)*e="invalid armor slot";return false;}
 q="2";keyValue(r.fields,"quality",q);int qi=0;try{size_t z=0;qi=std::stoi(q,&z);if(z!=q.size())qi=0;}catch(...){qi=0;}if(qi<1||qi>6){if(e)*e="quality must be 1..6";return false;}parsed.quality=static_cast<ArmorQuality>(qi-1);
 keyValue(r.fields,"material",mat);if(mat=="fabric")parsed.material=ArmorMaterial::Fabric;else if(mat=="ceramic")parsed.material=ArmorMaterial::Ceramic;else if(mat=="composite"||mat.empty())parsed.material=ArmorMaterial::Composite;else if(mat=="steel")parsed.material=ArmorMaterial::Steel;else if(mat=="titanium")parsed.material=ArmorMaterial::Titanium;else{if(e)*e="invalid material";return false;}
 if(!num(r,"durability",parsed.durability)||!num(r,"protection",parsed.protection)||!num(r,"mobilityPenalty",parsed.mobilityPenalty)||!num(r,"weightKg",parsed.weightKg)||!num(r,"priceMultiplier",parsed.priceMultiplier)){if(e)*e="invalid numeric armor field";return false;}
 if(!std::isfinite(parsed.durability)||parsed.durability<=0||parsed.protection<0||parsed.protection>1||parsed.mobilityPenalty<0||parsed.mobilityPenalty>1||parsed.weightKg<0||parsed.priceMultiplier<=0){if(e)*e="armor values out of valid range";return false;}
 c=std::move(parsed);return true;
}
bool MetaCatalog::CreateAmmo(const MetaRecord&r,AmmoDefinition&c,std::string*e)const{
 if(r.kind!="ammo"){if(e)*e="record is not ammo";return false;}
 AmmoDefinition parsed{};parsed.typeId=r.id;std::string q="2";keyValue(r.fields,"quality",q);int qi=0;
 try{size_t z=0;qi=std::stoi(q,&z);if(z!=q.size())qi=0;}catch(...){qi=0;}
 if(qi<1||qi>6){if(e)*e="ammo quality must be 1..6";return false;}parsed.quality=static_cast<AmmoQuality>(qi);const auto&defaults=AmmoFactory::Defaults(parsed.quality);parsed.damageMultiplier=defaults.damageMultiplier;parsed.penetrationMultiplier=defaults.penetrationMultiplier;parsed.velocityMultiplier=defaults.velocityMultiplier;parsed.priceMultiplier=defaults.priceMultiplier;
 if(!num(r,"damageMultiplier",parsed.damageMultiplier)||!num(r,"penetrationMultiplier",parsed.penetrationMultiplier)||!num(r,"velocityMultiplier",parsed.velocityMultiplier)||!num(r,"priceMultiplier",parsed.priceMultiplier)){if(e)*e="invalid numeric ammo field";return false;}
 if(parsed.damageMultiplier<=0||parsed.penetrationMultiplier<=0||parsed.velocityMultiplier<=0||parsed.priceMultiplier<=0){if(e)*e="ammo multipliers must be positive";return false;}
 c=std::move(parsed);return true;
}
bool MetaCatalog::CreateWeapon(const MetaRecord&r,WeaponConfig&c,std::string*e)const{
 if(r.kind!="weapon"){if(e)*e="record is not weapon";return false;}
 WeaponConfig parsed{};parsed.id=r.id;
 auto integer=[&](const char*k,int&v){auto i=r.fields.find(k);if(i==r.fields.end())return true;try{size_t z=0;int n=std::stoi(i->second,&z);if(z!=i->second.size()||n<0)return false;v=n;return true;}catch(...){return false;}};
 if(!integer("magazineCapacity",parsed.magazineCapacity)||!integer("initialReserve",parsed.initialReserve)||!num(r,"secondsPerShot",parsed.secondsPerShot)||!num(r,"reloadSeconds",parsed.reloadSeconds)){if(e)*e="invalid weapon numeric field";return false;}
 if(parsed.magazineCapacity<=0||parsed.secondsPerShot<=0||parsed.reloadSeconds<=0){if(e)*e="weapon capacity and timing values must be positive";return false;}
 c=std::move(parsed);return true;
}
}

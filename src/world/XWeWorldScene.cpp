#include "XWe/World/XWeWorldScene.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <mutex>
#include <regex>
#include <sstream>
#include <unordered_map>
namespace XWe::World { namespace {
using Attrs=std::unordered_map<std::string,std::string>;
Attrs ParseAttrs(const std::string& tag){Attrs a;static const std::regex re(R"attr(([A-Za-z_][A-Za-z0-9_-]*)\s*=\s*"([^"]*)")attr");for(auto i=std::sregex_iterator(tag.begin(),tag.end(),re);i!=std::sregex_iterator();++i)a[(*i)[1].str()]=(*i)[2].str();return a;}
std::string ReadText(const std::filesystem::path&p){std::ifstream f(p,std::ios::binary);if(!f)return{};std::ostringstream s;s<<f.rdbuf();return s.str();}
std::string Tag(const std::string&t,const char*n){auto p=t.find(std::string("<")+n);if(p==std::string::npos)return{};auto e=t.find('>',p);return e==std::string::npos?std::string{}:t.substr(p,e-p+1);}
bool BoolAttr(const Attrs&a,const char*k,bool d=true){auto i=a.find(k);return i==a.end()?d:(i->second=="true"||i->second=="1"||i->second=="yes");}
std::filesystem::path Resolve(const std::filesystem::path&b,const std::string&s){std::filesystem::path p=s;return p.is_absolute()?p:(b/p).lexically_normal();}
}
struct XWeWorldScene::Runtime{
 WorldStreamConfig cfg;AssetResolver resolver=nullptr;AssetRelease release=nullptr;void*user=nullptr;
 std::unordered_map<ChunkCoord,WorldChunkMeta,ChunkCoordHash> descriptors;std::mutex assetsMutex;
 std::unordered_map<ChunkCoord,std::vector<WorldAsset>,ChunkCoordHash> residentAssets;std::unique_ptr<WorldPartition>partition;
 bool Load(ChunkCoord c){auto it=descriptors.find(c);if(it==descriptors.end())return false;std::vector<WorldAsset>done;
  for(const auto&a:it->second.assets){bool ok=!resolver||resolver(a,c,user);if(!ok&&a.required){if(release)for(auto r=done.rbegin();r!=done.rend();++r)release(*r,c,user);return false;}if(ok)done.push_back(a);}
  {std::lock_guard l(assetsMutex);residentAssets[c]=std::move(done);}return true;}
 void Unload(ChunkCoord c){std::vector<WorldAsset>a;{std::lock_guard l(assetsMutex);auto i=residentAssets.find(c);if(i!=residentAssets.end()){a=std::move(i->second);residentAssets.erase(i);}}if(release)for(auto i=a.rbegin();i!=a.rend();++i)release(*i,c,user);}
};
XWeWorldScene::XWeWorldScene()=default;XWeWorldScene::~XWeWorldScene(){Shutdown();}
bool XWeWorldScene::LoadMeta(const std::filesystem::path&xml,const WorldStreamConfig&cfg,AssetResolver resolver,AssetRelease release,void*user,std::string*error){
 Shutdown();auto text=ReadText(xml);if(text.empty()){if(error)*error="Cannot read scene XML: "+xml.string();return false;}auto rootTag=Tag(text,"XWEWorldScene");const bool nativeScene=!rootTag.empty();if(!nativeScene)rootTag=Tag(text,"WorldScene");if(rootTag.empty()){if(error)*error="Unsupported scene document: expected XWEWorldScene root";return false;}auto root=ParseAttrs(rootTag);if(nativeScene&&(!root.contains("version")||root["version"]!="1")){if(error)*error="Unsupported XWEWorldScene version (expected 1)";return false;}WorldSceneMeta parsed;parsed.source=std::filesystem::absolute(xml);parsed.name=root.contains("name")?root["name"]:xml.stem().string();
 try{if(root.contains("chunkSize"))parsed.chunk_size=std::stof(root["chunkSize"]);if(root.contains("maxResidentChunks"))parsed.max_resident_chunks=std::stoul(root["maxResidentChunks"]);}catch(...){if(error)*error="Invalid numeric scene attributes";return false;}if(!(parsed.chunk_size>0)){if(error)*error="chunkSize must be positive";return false;}
 auto rt=std::make_unique<Runtime>();rt->cfg=cfg;rt->resolver=resolver;rt->release=release;rt->user=user;auto sceneDir=xml.parent_path();
 std::regex cr(R"(<Chunk\b([^>]*)>([\s\S]*?)</Chunk\s*>|<Chunk\b([^>]*)/>)");
 for(auto i=std::sregex_iterator(text.begin(),text.end(),cr);i!=std::sregex_iterator();++i){
  const bool block=(*i)[1].matched;auto chunkTag=std::string("<Chunk ")+(block?(*i)[1].str():(*i)[3].str())+">";auto a=ParseAttrs(chunkTag);if(!a.contains("x")||!a.contains("z"))continue;WorldChunkMeta cm;
  try{cm.coord={std::stoi(a["x"]),std::stoi(a["z"])};}catch(...){if(error)*error="Invalid chunk coordinates";return false;}
  if(a.contains("meta"))cm.meta_path=Resolve(sceneDir,a["meta"]);auto ct=cm.meta_path.empty()?(block?(*i)[2].str():chunkTag):ReadText(cm.meta_path);if(!cm.meta_path.empty()&&ct.empty()){if(error)*error="Cannot read chunk meta "+cm.meta_path.string();return false;}
  auto base=cm.meta_path.empty()?sceneDir:cm.meta_path.parent_path();std::regex ar(R"(<(?:Object|Asset)\b[^>]*>)");for(auto j=std::sregex_iterator(ct.begin(),ct.end(),ar);j!=std::sregex_iterator();++j){auto aa=ParseAttrs(j->str());WorldAsset asset;asset.id=aa.contains("id")?aa["id"]:"";asset.kind=aa.contains("kind")?aa["kind"]:"mesh";asset.required=BoolAttr(aa,"required");
   auto number=[&](const char*key,float&out){if(aa.contains(key)){try{out=std::stof(aa[key]);}catch(...){throw std::runtime_error(std::string("Invalid numeric attribute: ")+key);}}};
   try{number("x",asset.transform.x);number("y",asset.transform.y);number("z",asset.transform.z);number("pitch",asset.transform.pitch);number("yaw",asset.transform.yaw);number("roll",asset.transform.roll);number("sx",asset.transform.scaleX);number("sy",asset.transform.scaleY);number("sz",asset.transform.scaleZ);}catch(const std::exception&e){if(error)*error=e.what();return false;}
   if(aa.contains("meta"))asset.meta_path=Resolve(base,aa["meta"]);if(aa.contains("path"))asset.asset_path=Resolve(cfg.asset_root.empty()?base:cfg.asset_root,aa["path"]);if(asset.meta_path.empty()&&asset.asset_path.empty()){if(error)*error="Object/Asset requires meta or path";return false;}cm.assets.push_back(std::move(asset));}
  if(rt->descriptors.contains(cm.coord)){if(error)*error="Duplicate chunk coordinates in scene";return false;}
  parsed.chunks.push_back(cm);rt->descriptors.emplace(cm.coord,std::move(cm));
 }
 if(parsed.chunks.empty()){if(error)*error="No Chunk declarations found";return false;}Runtime*raw=rt.get();rt->partition=std::make_unique<WorldPartition>([raw](ChunkCoord c){return raw->Load(c);},[raw](ChunkCoord c){raw->Unload(c);},std::max(1u,cfg.worker_count));meta_=std::move(parsed);runtime_=std::move(rt);return true;
}
void XWeWorldScene::Shutdown(){auto runtime=std::move(runtime_);if(runtime){runtime->partition->Stop();std::vector<std::pair<ChunkCoord,std::vector<WorldAsset>>> resident;{std::lock_guard l(runtime->assetsMutex);resident.reserve(runtime->residentAssets.size());for(auto&entry:runtime->residentAssets)resident.emplace_back(entry.first,std::move(entry.second));runtime->residentAssets.clear();}const auto release=runtime->release;void* user=runtime->user;if(release)for(auto&[coord,assets]:resident)for(auto i=assets.rbegin();i!=assets.rend();++i)release(*i,coord,user);}meta_={};}
bool XWeWorldScene::RequestChunk(ChunkCoord c){return runtime_&&runtime_->descriptors.contains(c)&&runtime_->partition->RequestLoad(c);}bool XWeWorldScene::ReleaseChunk(ChunkCoord c){return runtime_&&runtime_->partition->RequestUnload(c);}
void XWeWorldScene::UpdateStreaming(float x,float z){
 if(!runtime_||!std::isfinite(x)||!std::isfinite(z))return;
 auto sz=meta_.chunk_size;ChunkCoord center{int(std::floor(x/sz)),int(std::floor(z/sz))};
 int radius=int(std::ceil(runtime_->cfg.load_radius_chunks));
 float unload=std::max(runtime_->cfg.unload_radius_chunks,runtime_->cfg.load_radius_chunks);
 auto snaps=runtime_->partition->Snapshot();std::unordered_map<ChunkCoord,ChunkState,ChunkCoordHash>states;
 for(auto s:snaps)states[s.coord]=s.state;
 std::vector<std::pair<float,ChunkCoord>> candidates;
 for(auto&[coord,desc]:runtime_->descriptors){float dx=float(coord.x-center.x),dz=float(coord.z-center.z),dist=std::sqrt(dx*dx+dz*dz);if(dist<=radius)candidates.emplace_back(dist,coord);}
 std::sort(candidates.begin(),candidates.end(),[](const auto&a,const auto&b){return a.first<b.first;});
 std::uint32_t cap=runtime_->cfg.max_resident_chunks?runtime_->cfg.max_resident_chunks:meta_.max_resident_chunks;
 if(cap==0)cap=static_cast<std::uint32_t>(candidates.size());
 if(candidates.size()>cap)candidates.resize(cap);
 for(auto&[dist,coord]:candidates){auto i=states.find(coord);if(i==states.end()||i->second==ChunkState::Unloaded||i->second==ChunkState::Failed)RequestChunk(coord);}
 for(auto&[coord,desc]:runtime_->descriptors){float dx=float(coord.x-center.x),dz=float(coord.z-center.z),dist=std::sqrt(dx*dx+dz*dz);auto i=states.find(coord);bool selected=std::any_of(candidates.begin(),candidates.end(),[&](const auto&p){return p.second==coord;});if(!selected&&(dist>unload||dist<=radius)&&i!=states.end()&&i->second==ChunkState::Loaded)ReleaseChunk(coord);}
}
ChunkState XWeWorldScene::GetChunkState(ChunkCoord c)const{return runtime_?runtime_->partition->GetState(c):ChunkState::Unloaded;}std::vector<ChunkSnapshot>XWeWorldScene::GetChunkStates()const{return runtime_?runtime_->partition->Snapshot():std::vector<ChunkSnapshot>{};}const WorldSceneMeta&XWeWorldScene::SceneMeta()const noexcept{return meta_;}
} // namespace XWe::World

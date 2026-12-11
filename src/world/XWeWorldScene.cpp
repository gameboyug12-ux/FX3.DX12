#include "XWe/World/XWeWorldScene.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <mutex>
#include <regex>
#include <sstream>
#include <unordered_map>

namespace XWe::World {
namespace {
using Attrs=std::unordered_map<std::string,std::string>;
Attrs ParseAttrs(const std::string& tag) {
 Attrs a; static const std::regex re(R"(([A-Za-z_][A-Za-z0-9_-]*)\s*=\s*"([^"]*)")");
 for(auto i=std::sregex_iterator(tag.begin(),tag.end(),re);i!=std::sregex_iterator();++i) a[(*i)[1].str()]=(*i)[2].str();
 return a;
}
std::string ReadText(const std::filesystem::path& p) { std::ifstream f(p,std::ios::binary); if(!f)return {}; std::ostringstream s;s<<f.rdbuf();return s.str(); }
std::string Tag(const std::string& text,const char* name) { auto p=text.find(std::string("<")+name); if(p==std::string::npos)return {};auto e=text.find('>',p);return e==std::string::npos?std::string{}:text.substr(p,e-p+1); }
bool BoolAttr(const Attrs&a,const char*k,bool def=true){auto i=a.find(k);if(i==a.end())return def;return i->second=="true"||i->second=="1"||i->second=="yes";}
std::filesystem::path Resolve(const std::filesystem::path& base,const std::string& s){std::filesystem::path p=s;return p.is_absolute()?p:(base/p).lexically_normal();}
}
struct XWeWorldScene::Runtime {
 WorldStreamConfig cfg; AssetResolver resolver=nullptr; AssetRelease release=nullptr; void* user=nullptr;
 std::unordered_map<ChunkCoord,WorldChunkMeta,ChunkCoordHash> descriptors;
 std::mutex assetsMutex; std::unordered_map<ChunkCoord,std::vector<WorldAsset>,ChunkCoordHash> residentAssets;
 std::unique_ptr<WorldPartition> partition;
 bool Load(ChunkCoord c){
  auto it=descriptors.find(c); if(it==descriptors.end())return false;
  std::vector<WorldAsset> done;
  for(const auto&a:it->second.assets){bool ok=!resolver||resolver(a,c,user);if(!ok&&a.required){if(release)for(auto r=done.rbegin();r!=done.rend();++r)release(*r,c,user);return false;}if(ok)done.push_back(a);}
  {std::lock_guard l(assetsMutex);residentAssets[c]=std::move(done);}return true;
 }
 void Unload(ChunkCoord c){std::vector<WorldAsset> assets;{std::lock_guard l(assetsMutex);auto i=residentAssets.find(c);if(i!=residentAssets.end()){assets=std::move(i->second);residentAssets.erase(i);}}if(release)for(auto i=assets.rbegin();i!=assets.rend();++i)release(*i,c,user);}
};
XWeWorldScene::XWeWorldScene()=default;
XWeWorldScene::~XWeWorldScene(){Shutdown();}
bool XWeWorldScene::LoadMeta(const std::filesystem::path& xml,const WorldStreamConfig& cfg,AssetResolver resolver,AssetRelease release,void* user,std::string* error){
 Shutdown();auto sceneText=ReadText(xml);if(sceneText.empty()){if(error)*error="Cannot read scene XML: "+xml.string();return false;}
 auto root=ParseAttrs(Tag(sceneText,"WorldScene"));WorldSceneMeta parsed;parsed.source=std::filesystem::absolute(xml);parsed.name=root.contains("name")?root["name"]:xml.stem().string();
 try{if(root.contains("chunkSize"))parsed.chunk_size=std::stof(root["chunkSize"]);if(root.contains("maxResidentChunks"))parsed.max_resident_chunks=static_cast<std::uint32_t>(std::stoul(root["maxResidentChunks"]));}catch(...){if(error)*error="Invalid numeric WorldScene attributes";return false;}
 if(!(parsed.chunk_size>0)){if(error)*error="chunkSize must be positive";return false;}
 auto rt=std::make_unique<Runtime>();rt->cfg=cfg;rt->resolver=resolver;rt->release=release;rt->user=user;
 const auto sceneDir=xml.parent_path();std::regex chunkRe(R"(<Chunk\b[^>]*>)");
 for(auto i=std::sregex_iterator(sceneText.begin(),sceneText.end(),chunkRe);i!=std::sregex_iterator();++i){auto a=ParseAttrs(i->str());if(!a.contains("x")||!a.contains("z"))continue;WorldChunkMeta cm;
  try{cm.coord={std::stoi(a["x"]),std::stoi(a["z"]);}}catch(...){if(error)*error="Invalid chunk coordinates";return false;}
  if(a.contains("meta"))cm.meta_path=Resolve(sceneDir,a["meta"]);
  std::string chunkText=cm.meta_path.empty()?i->str():ReadText(cm.meta_path);
  if(!cm.meta_path.empty()&&chunkText.empty()){if(error)*error="Cannot read chunk meta: "+cm.meta_path.string();return false;}
  const auto base=cm.meta_path.empty()?sceneDir:cm.meta_path.parent_path();std::regex assetRe(R"(<Asset\b[^>]*>)");
  for(auto j=std::sregex_iterator(chunkText.begin(),chunkText.end(),assetRe);j!=std::sregex_iterator();++j){auto aa=ParseAttrs(j->str());WorldAsset asset;
   asset.id=aa.contains("id")?aa["id"]:"";asset.kind=aa.contains("kind")?aa["kind"]:"mesh";asset.required=BoolAttr(aa,"required");
   if(aa.contains("meta"))asset.meta_path=Resolve(base,aa["meta"]);if(aa.contains("path"))asset.asset_path=Resolve(cfg.asset_root.empty()?base:cfg.asset_root,aa["path"]);
   if(asset.meta_path.empty()&&asset.asset_path.empty()){if(error)*error="Asset needs meta or path attribute";return false;}cm.assets.push_back(std::move(asset));
  }
  parsed.chunks.push_back(cm);rt->descriptors[cm.coord]=std::move(cm);
 }
 if(parsed.chunks.empty()){if(error)*error="WorldScene contains no Chunk entries";return false;}
 const auto workers=std::max(1u,cfg.worker_count);
 Runtime* raw=rt.get();rt->partition=std::make_unique<WorldPartition>([raw](ChunkCoord c){return raw->Load(c);},[raw](ChunkCoord c){raw->Unload(c);},workers);
 meta_=std::move(parsed);runtime_=std::move(rt);return true;
}
void XWeWorldScene::Shutdown(){if(runtime_){runtime_->partition->Stop();for(auto&[c,a]:runtime_->residentAssets)if(runtime_->release)for(auto i=a.rbegin();i!=a.rend();++i)runtime_->release(*i,c,runtime_->user);runtime_.reset();}meta_={};}
bool XWeWorldScene::RequestChunk(ChunkCoord c){return runtime_&&runtime_->descriptors.contains(c)&&runtime_->partition->RequestLoad(c);}
bool XWeWorldScene::ReleaseChunk(ChunkCoord c){return runtime_&&runtime_->partition->RequestUnload(c);}
void XWeWorldScene::UpdateStreaming(float wx,float wz){if(!runtime_||!std::isfinite(wx)||!std::isfinite(wz))return;const float size=meta_.chunk_size;ChunkCoord center{static_cast<int>(std::floor(wx/size)),static_cast<int>(std::floor(wz/size))};
 const int load=static_cast<int>(std::ceil(runtime_->cfg.load_radius_chunks));const float unload=std::max(runtime_->cfg.unload_radius_chunks,runtime_->cfg.load_radius_chunks);
 auto states=runtime_->partition->Snapshot();std::unordered_map<ChunkCoord,ChunkState,ChunkCoordHash> known;for(auto s:states)known[s.coord]=s.state;
 for(auto&[c,d]:runtime_->descriptors){float dx=float(c.x-center.x),dz=float(c.z-center.z),dist=std::sqrt(dx*dx+dz*dz);if(dist<=load){if(!known.contains(c)||known[c]==ChunkState::Unloaded||known[c]==ChunkState::Failed)RequestChunk(c);}else if(dist>unload&&known.contains(c)&&known[c]==ChunkState::Loaded)ReleaseChunk(c);}
}
ChunkState XWeWorldScene::GetChunkState(ChunkCoord c)const{return runtime_?runtime_->partition->GetState(c):ChunkState::Unloaded;}
std::vector<ChunkSnapshot>XWeWorldScene::GetChunkStates()const{return runtime_?runtime_->partition->Snapshot():std::vector<ChunkSnapshot>{};}
const WorldSceneMeta&XWeWorldScene::SceneMeta()const noexcept{return meta_;}
} // namespace XWe::World

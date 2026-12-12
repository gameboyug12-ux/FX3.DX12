#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>
#include "XWe/World/WorldExport.hpp"
#include "XWe/World/WorldPartition.hpp"
namespace XWe::World {
struct WorldTransform final { float x=0,y=0,z=0; float pitch=0,yaw=0,roll=0; float scaleX=1,scaleY=1,scaleZ=1; };
struct WorldAsset final {
 std::string id; std::filesystem::path meta_path,asset_path; std::string kind="mesh"; bool required=true; WorldTransform transform{};
};
struct WorldChunkMeta final { ChunkCoord coord{}; std::filesystem::path meta_path; std::vector<WorldAsset> assets; };
struct WorldSceneMeta final { std::string name; std::filesystem::path source; float chunk_size=128.0f; std::uint32_t max_resident_chunks=64; std::vector<WorldChunkMeta> chunks; };
struct WorldStreamConfig final { std::filesystem::path asset_root; std::uint32_t worker_count=2; float load_radius_chunks=2.0f,unload_radius_chunks=3.0f; std::uint32_t max_resident_chunks=64; };
class XWE_WORLD_API XWeWorldScene final {
public:
 using AssetResolver=bool(*)(const WorldAsset&,ChunkCoord,void*);
 using AssetRelease=void(*)(const WorldAsset&,ChunkCoord,void*);
 XWeWorldScene();~XWeWorldScene();XWeWorldScene(const XWeWorldScene&)=delete;XWeWorldScene&operator=(const XWeWorldScene&)=delete;
 bool LoadMeta(const std::filesystem::path&,const WorldStreamConfig&,AssetResolver,AssetRelease,void* user=nullptr,std::string* error=nullptr);
 void Shutdown();bool RequestChunk(ChunkCoord);bool ReleaseChunk(ChunkCoord);void UpdateStreaming(float world_x,float world_z);
 [[nodiscard]]ChunkState GetChunkState(ChunkCoord)const;[[nodiscard]]std::vector<ChunkSnapshot>GetChunkStates()const;[[nodiscard]]const WorldSceneMeta&SceneMeta()const noexcept;
private:struct Runtime;std::unique_ptr<Runtime>runtime_;WorldSceneMeta meta_;
};
}
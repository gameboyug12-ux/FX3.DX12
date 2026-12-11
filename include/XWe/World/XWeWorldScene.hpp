#pragma once
#if defined(_WIN32)
# if defined(XWE_WORLD_BUILD)
#  define XWE_WORLD_API __declspec(dllexport)
# else
#  define XWE_WORLD_API __declspec(dllimport)
# endif
#else
# define XWE_WORLD_API
#endif
#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "XWe/World/WorldPartition.hpp"

namespace XWe::World {

struct WorldAsset final {
    std::string id;
    std::filesystem::path meta_path;
    std::filesystem::path asset_path;
    std::string kind;
    bool required = true;
};

struct WorldChunkMeta final {
    ChunkCoord coord{};
    std::filesystem::path meta_path;
    std::vector<WorldAsset> assets;
};

struct WorldSceneMeta final {
    std::string name;
    std::filesystem::path source;
    float chunk_size = 128.0f;
    std::uint32_t max_resident_chunks = 64;
    std::vector<WorldChunkMeta> chunks;
};

struct WorldStreamConfig final {
    std::filesystem::path asset_root;
    std::uint32_t worker_count = 2;
    float load_radius_chunks = 2.0f;
    float unload_radius_chunks = 3.0f;
    std::uint32_t max_resident_chunks = 64;
};

// XML-backed scene descriptor + runtime chunk residency coordinator.
// AssetResolver/AssetRelease are engine integration hooks: resolve models,
// textures, collision, etc. Actual GPU uploads should be marshalled to render thread.
class XWE_WORLD_API XWeWorldScene final {
public:
    using AssetResolver = bool (*)(const WorldAsset&, ChunkCoord, void* user);
    using AssetRelease = void (*)(const WorldAsset&, ChunkCoord, void* user);

    XWeWorldScene();
    ~XWeWorldScene();
    XWeWorldScene(const XWeWorldScene&) = delete;
    XWeWorldScene& operator=(const XWeWorldScene&) = delete;

    bool LoadMeta(const std::filesystem::path& xml, const WorldStreamConfig& config,
                  AssetResolver resolver, AssetRelease release, void* user = nullptr,
                  std::string* error = nullptr);
    void Shutdown();

    // Runtime streaming requests in chunk coordinates.
    bool RequestChunk(ChunkCoord coord);
    bool ReleaseChunk(ChunkCoord coord);
    void UpdateStreaming(float world_x, float world_z);
    [[nodiscard]] ChunkState GetChunkState(ChunkCoord coord) const;
    [[nodiscard]] std::vector<ChunkSnapshot> GetChunkStates() const;
    [[nodiscard]] const WorldSceneMeta& SceneMeta() const noexcept;

private:
    struct Runtime;
    std::unique_ptr<Runtime> runtime_;
    WorldSceneMeta meta_;
};

} // namespace XWe::World

#include "XWe/World/XWeWorldScene.hpp"
#include <atomic>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <thread>

using namespace XWe::World;
namespace {
std::atomic<int> resolved{0};
std::atomic<int> released{0};
bool ResolveAsset(const WorldAsset& asset, ChunkCoord, void*) {
    if (asset.kind != "mesh" || asset.asset_path.empty()) return false;
    ++resolved;
    return true;
}
void ReleaseAsset(const WorldAsset&, ChunkCoord, void*) { ++released; }
bool WaitFor(XWeWorldScene& scene, ChunkCoord coord, ChunkState expected) {
    for (int i=0; i<200; ++i) {
        if (scene.GetChunkState(coord)==expected) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return scene.GetChunkState(coord)==expected;
}
}
int main() {
    const auto path=std::filesystem::temp_directory_path()/"xwe_world_scene_smoke.xweworldscene";
    {
        std::ofstream file(path);
        file << "<?xml version=\"1.0\"?>\n"
             << "<XWEWorldScene version=\"1\" name=\"SmokeWorld\">\n"
             << "  <Streaming><Chunk x=\"0\" z=\"0\">\n"
             << "    <Object id=\"test_mesh\" kind=\"mesh\" path=\"mesh.obj\" required=\"true\"/>\n"
             << "  </Chunk></Streaming>\n"
             << "</XWEWorldScene>\n";
        assert(static_cast<bool>(file));
    }
    XWeWorldScene scene;
    WorldStreamConfig cfg;
    cfg.worker_count=1;
    cfg.asset_root=path.parent_path();
    std::string error;
    assert(scene.LoadMeta(path,cfg,&ResolveAsset,&ReleaseAsset,nullptr,&error));
    assert(scene.SceneMeta().name=="SmokeWorld");
    assert(scene.SceneMeta().chunks.size()==1);
    assert(scene.RequestChunk({0,0}));
    assert(WaitFor(scene,{0,0},ChunkState::Loaded));
    assert(resolved==1);
    assert(scene.ReleaseChunk({0,0}));
    assert(WaitFor(scene,{0,0},ChunkState::Unloaded));
    assert(released==1);
    scene.Shutdown();

    {
        std::ofstream file(path,std::ios::trunc);
        file << "<XWEWorldScene version=\"99\"><Chunk x=\"0\" z=\"0\"/></XWEWorldScene>";
    }
    assert(!scene.LoadMeta(path,cfg,&ResolveAsset,&ReleaseAsset,nullptr,&error));
    std::error_code ec;
    std::filesystem::remove(path,ec);
}

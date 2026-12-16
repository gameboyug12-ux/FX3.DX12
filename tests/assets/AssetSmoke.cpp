#include "XWe/Assets/Mesh.hpp"
#include "XWe/Assets/XWTX.hpp"
#include <filesystem>
#include <exception>
#include <fstream>
#include <string>

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (false)

int main() {
    const char* obj="v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf 1 2 3 4\n";
    auto mesh=XWe::Assets::Mesh::FromOBJ(obj);
    CHECK(mesh.TriangleCount()==2 && mesh.hasBounds && mesh.boundsMax.x==1.0f);

    // OBJ negative indices and independent position/UV/normal indices.
    const char* indexed="v 0 0 0\nv 2 0 0\nv 0 2 0\nvt 0 0\nvt 1 0\nvt 0 1\nvn 0 0 1\nf -3/1/1 -2/2/1 -1/3/1\n";
    auto indexedMesh=XWe::Assets::Mesh::FromOBJ(indexed);
    CHECK(indexedMesh.TriangleCount()==1);
    CHECK(indexedMesh.triangles[0].a.hasUV && indexedMesh.triangles[0].a.hasNormal);
    CHECK(indexedMesh.triangles[0].c.position.y==2.0f);

    XWe::Assets::ObjLoadOptions limits;
    limits.maxPositions=2;
    bool rejected=false;
    try { (void)XWe::Assets::Mesh::FromOBJ(obj,limits); }
    catch (const std::exception&) { rejected=true; }
    CHECK(rejected);
    limits=XWe::Assets::ObjLoadOptions{};
    limits.maxInputBytes=4;
    rejected=false;
    try { (void)XWe::Assets::Mesh::FromOBJ(obj,limits); }
    catch (const std::exception&) { rejected=true; }
    CHECK(rejected);
    rejected=false;
    try { (void)XWe::Assets::Mesh::FromOBJ("v nan 0 0\n"); }
    catch (const std::exception&) { rejected=true; }
    CHECK(rejected);

    const auto path=std::filesystem::temp_directory_path()/"xwe_asset_smoke_roundtrip.xwtx";
    XWe::Assets::ImageRGBA source;
    source.width=2; source.height=2;
    source.pixels={255,0,0,255, 0,255,0,255, 0,0,255,255, 255,255,255,255};
    std::string error;
    CHECK(XWe::Assets::XWTX::Save(path.string(),source,&error));
    XWe::Assets::ImageRGBA decoded;
    CHECK(XWe::Assets::XWTX::Load(path.string(),decoded,&error));
    CHECK(decoded.width==source.width && decoded.height==source.height);
    CHECK(decoded.pixels==source.pixels);
    XWe::Assets::ImageRGBA invalid;
    CHECK(!XWe::Assets::XWTX::Save(path.string(),invalid,&error));
    CHECK(XWe::Assets::XWTX::Load(path.string(),decoded,&error));
    CHECK(decoded.pixels==source.pixels);
    {
        std::ofstream bad(path,std::ios::binary|std::ios::trunc);
        CHECK(static_cast<bool>(bad));
        bad.write("XWTX0001",8);
        CHECK(static_cast<bool>(bad));
    }
    decoded.width=7; decoded.height=9; decoded.pixels={1,2,3,4};
    CHECK(!XWe::Assets::XWTX::Load(path.string(),decoded,&error));
    CHECK(decoded.width==0 && decoded.height==0 && decoded.pixels.empty());
    std::error_code ec; std::filesystem::remove(path,ec);
    return 0;
}

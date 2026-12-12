#include "XWe/Assets/Mesh.hpp"
#include "XWe/Assets/XWTX.hpp"
#include <filesystem>
#include <fstream>
#include <string>

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (false)

int main() {
    const char* obj="v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf 1 2 3 4\n";
    auto mesh=XWe::Assets::Mesh::FromOBJ(obj);
    CHECK(mesh.TriangleCount()==2 && mesh.hasBounds && mesh.boundsMax.x==1.0f);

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

    // Invalid input must not truncate or replace a previously valid destination.
    XWe::Assets::ImageRGBA invalid;
    CHECK(!XWe::Assets::XWTX::Save(path.string(),invalid,&error));
    CHECK(XWe::Assets::XWTX::Load(path.string(),decoded,&error));
    CHECK(decoded.pixels==source.pixels);

    // Reject truncated files and reset the output object on failure.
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

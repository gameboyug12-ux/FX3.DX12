#include "XWe/Assets/Mesh.hpp"
#include "XWe/Assets/XWTX.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>

int main() {
    const char* obj="v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf 1 2 3 4\n";
    auto mesh=XWe::Assets::Mesh::FromOBJ(obj);
    assert(mesh.TriangleCount()==2 && mesh.hasBounds && mesh.boundsMax.x==1.0f);

    const auto path=std::filesystem::temp_directory_path()/"xwe_asset_smoke_roundtrip.xwtx";
    XWe::Assets::ImageRGBA source;
    source.width=2; source.height=2;
    source.pixels={255,0,0,255, 0,255,0,255, 0,0,255,255, 255,255,255,255};
    std::string error;
    assert(XWe::Assets::XWTX::Save(path.string(),source,&error));
    XWe::Assets::ImageRGBA decoded;
    assert(XWe::Assets::XWTX::Load(path.string(),decoded,&error));
    assert(decoded.width==source.width && decoded.height==source.height);
    assert(decoded.pixels==source.pixels);

    // Reject truncated files and guarantee the output object is reset on failure.
    {
        std::ofstream bad(path,std::ios::binary|std::ios::trunc);
        bad.write("XWTX0001",8);
    }
    decoded.width=7; decoded.height=9; decoded.pixels={1,2,3,4};
    assert(!XWe::Assets::XWTX::Load(path.string(),decoded,&error));
    assert(decoded.width==0 && decoded.height==0 && decoded.pixels.empty());
    std::error_code ec; std::filesystem::remove(path,ec);
    return 0;
}

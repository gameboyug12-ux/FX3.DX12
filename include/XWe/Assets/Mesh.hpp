#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>
#if defined(_WIN32)
# if defined(XWE_ASSETS_BUILD)
#  define XWE_ASSETS_API __declspec(dllexport)
# else
#  define XWE_ASSETS_API __declspec(dllimport)
# endif
#else
# define XWE_ASSETS_API
#endif
namespace XWe::Assets {
struct Vec2 { float x=0,y=0; };
struct Vec3 { float x=0,y=0,z=0; };
struct Vertex { Vec3 position{},normal{}; Vec2 uv{}; bool hasNormal=false,hasUV=false; };
struct Triangle { Vertex a{},b{},c{}; };

// Defensive limits for untrusted or unexpectedly large interchange files.
struct ObjLoadOptions final {
    std::size_t maxInputBytes = 256u * 1024u * 1024u;
    std::size_t maxPositions = 8u * 1024u * 1024u;
    std::size_t maxTexcoords = 8u * 1024u * 1024u;
    std::size_t maxNormals = 8u * 1024u * 1024u;
    std::size_t maxFaceVertices = 1u * 1024u * 1024u;
    std::size_t maxTriangles = 16u * 1024u * 1024u;
    bool generateMissingNormals = true;
};
struct Mesh final {
    std::vector<Triangle> triangles;
    Vec3 boundsMin{},boundsMax{};
    bool hasBounds=false;
    static XWE_ASSETS_API Mesh FromOBJ(std::string_view text);
    static XWE_ASSETS_API Mesh FromOBJ(std::string_view text,const ObjLoadOptions& options);
    static XWE_ASSETS_API Mesh LoadOBJ(const std::string& path);
    static XWE_ASSETS_API Mesh LoadOBJ(const std::string& path,const ObjLoadOptions& options);
    [[nodiscard]] XWE_ASSETS_API std::size_t TriangleCount()const noexcept{return triangles.size();}
};
}

#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include <utility>
#include <algorithm>
#include <cmath>

namespace XWe::Mesh {

struct Vertex final {
    float position[3]{};
    float normal[3]{0.0f,1.0f,0.0f};
    float texcoord[2]{};
    float tangent[4]{1.0f,0.0f,0.0f,1.0f};
};
struct Bounds final {
    float min[3]{}, max[3]{};
    bool valid=false;
    void Include(const float p[3]) noexcept {
        if(!valid){for(int i=0;i<3;++i)min[i]=max[i]=p[i];valid=true;return;}
        for(int i=0;i<3;++i){min[i]=(std::min)(min[i],p[i]);max[i]=(std::max)(max[i],p[i]);}
    }
};
struct Submesh final {
    std::uint32_t first_index=0,index_count=0;
    std::int32_t base_vertex=0;
    std::uint32_t material_index=0;
};
struct MeshData final {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    std::vector<Submesh> submeshes;
    Bounds bounds;
    std::string name;
    bool Validate() const noexcept {
        if(vertices.empty()||indices.empty())return false;
        for(auto i:indices)if(i>=vertices.size())return false;
        for(const auto&s:submeshes)if(static_cast<std::uint64_t>(s.first_index)+s.index_count>indices.size())return false;
        return true;
    }
    void RecalculateBounds() noexcept {bounds={};for(const auto&v:vertices)bounds.Include(v.position);}
};

} // namespace XWe::Mesh

#pragma once

#include <cstdint>

namespace XWe::Rendering {

struct VisibilityConfig final {
    bool frustum_culling = true;
    bool occlusion_culling = true;
    bool use_hierarchical_z_buffer = true;
    bool use_gpu_indirect_draws = true;
    bool use_mesh_lod = true;
    bool use_hierarchical_lod = true;
    bool instance_culling = true;

    // HZB is conservative: newly visible/uncertain objects must not be culled.
    std::uint32_t hzb_mip_bias = 0;
    std::uint32_t occlusion_query_frame_lag = 0;
};

} // namespace XWe::Rendering

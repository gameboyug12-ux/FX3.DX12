#pragma once

#include <cmath>

namespace XWe::World {

struct WorldPosition final { double x=0.0, y=0.0, z=0.0; };
struct LocalPosition final { float x=0.0f, y=0.0f, z=0.0f; };

class WorldOrigin final {
public:
    explicit WorldOrigin(double rebase_threshold_m = 10'000.0, double snap_m = 1'000.0)
        : threshold_(rebase_threshold_m), snap_(snap_m) {}
    [[nodiscard]] WorldPosition Origin() const noexcept { return origin_; }
    [[nodiscard]] LocalPosition ToLocal(WorldPosition p) const noexcept {
        return {static_cast<float>(p.x-origin_.x), static_cast<float>(p.y-origin_.y),
                static_cast<float>(p.z-origin_.z)};
    }
    [[nodiscard]] WorldPosition ToWorld(LocalPosition p) const noexcept {
        return {origin_.x+p.x, origin_.y+p.y, origin_.z+p.z};
    }
    // Returns true when origin moved; caller must shift scene transforms by -delta.
    bool UpdateForCamera(WorldPosition camera, WorldPosition& delta) noexcept {
        const double dx=camera.x-origin_.x, dy=camera.y-origin_.y, dz=camera.z-origin_.z;
        if (dx*dx+dy*dy+dz*dz < threshold_*threshold_) { delta={}; return false; }
        const auto snap=[this](double v){ return snap_>0.0 ? std::floor(v/snap_+0.5)*snap_ : v; };
        WorldPosition next{snap(camera.x),snap(camera.y),snap(camera.z)};
        delta={next.x-origin_.x,next.y-origin_.y,next.z-origin_.z};
        origin_=next;
        return true;
    }
private:
    double threshold_, snap_;
    WorldPosition origin_{};
};
} // namespace XWe::World

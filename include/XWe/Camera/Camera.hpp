#pragma once

#include <algorithm>

namespace XWe::Camera {

struct CameraSettings final {
    float vertical_fov_degrees = 75.0f;
    float near_clip = 0.1f;
    float far_clip = 10000.0f;
    float aspect_ratio = 16.0f / 9.0f;

    [[nodiscard]] bool IsValid() const noexcept {
        return vertical_fov_degrees > 1.0f
            && vertical_fov_degrees < 179.0f
            && near_clip > 0.0f
            && far_clip > near_clip
            && aspect_ratio > 0.0f;
    }

    void Resize(unsigned int width, unsigned int height) noexcept {
        if (width == 0 || height == 0) {
            return;
        }
        aspect_ratio = static_cast<float>(width) / static_cast<float>(height);
    }
};

} // namespace XWe::Camera

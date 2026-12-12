#pragma once

namespace XWe::Gameplay {

struct Vec3 final {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct Transform final {
    Vec3 position{};
    Vec3 rotation_euler_degrees{};
    Vec3 scale{1.0f, 1.0f, 1.0f};
};

} // namespace XWe::Gameplay

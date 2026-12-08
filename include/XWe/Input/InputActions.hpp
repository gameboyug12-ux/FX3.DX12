#pragma once

#include <array>
#include <cstddef>

namespace XWe::Input {

enum class GameplayAction : std::size_t {
    MoveForward,
    MoveBackward,
    MoveLeft,
    MoveRight,
    Jump,
    Sprint,
    Crouch,
    Interact,
    Fire,
    Aim,
    Count
};

struct ActionState final {
    bool pressed = false;
    bool held = false;
    bool released = false;
    float value = 0.0f;
};

class GameplayInputFrame final {
public:
    [[nodiscard]] const ActionState& Get(GameplayAction action) const noexcept {
        return actions_[static_cast<std::size_t>(action)];
    }

    void Set(GameplayAction action, ActionState state) noexcept {
        actions_[static_cast<std::size_t>(action)] = state;
    }

private:
    std::array<ActionState, static_cast<std::size_t>(GameplayAction::Count)> actions_{};
};

} // namespace XWe::Input

#pragma once

#include "XWe/Gameplay/Transform.hpp"

#include <cstdint>
#include <string_view>

namespace XWe::Gameplay {

struct InteractionContext final {
    std::uint64_t instigator_id = 0;
    Vec3 interaction_point{};
    Vec3 view_direction{};
};

enum class InteractionResult : std::uint8_t {
    Ignored,
    Accepted,
    Completed,
    Failed
};

// Implement this on gameplay objects that can be inspected, used, opened,
// picked up, activated, or otherwise interacted with by a player/AI.
class IInteractiveObject {
public:
    virtual ~IInteractiveObject() = default;

    [[nodiscard]] virtual std::uint64_t GetInteractionId() const noexcept = 0;
    [[nodiscard]] virtual std::string_view GetInteractionPrompt() const noexcept = 0;
    [[nodiscard]] virtual bool CanInteract(
        const InteractionContext& context) const = 0;

    virtual InteractionResult Interact(const InteractionContext& context) = 0;
};

} // namespace XWe::Gameplay

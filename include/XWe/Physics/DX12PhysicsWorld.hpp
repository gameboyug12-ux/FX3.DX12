#pragma once

#include "XWe/Physics/IPhysicsWorld.hpp"
#include "XWe/Physics/DX12ComputePhysicsBackend.hpp"

namespace XWe::Physics {

class DX12PhysicsWorld final : public IPhysicsWorld {
public:
    [[nodiscard]] HRESULT Initialize(ID3D12Device* device,
        const std::filesystem::path& compiled_compute_shader) noexcept;
    void Shutdown() noexcept;

    [[nodiscard]] PhysicsObjectID CreateObject(const PhysicsObjectDesc& desc);
    bool DestroyObject(PhysicsObjectID id);
    [[nodiscard]] PhysicsObjectState* GetState(PhysicsObjectID id) noexcept;
    [[nodiscard]] const PhysicsObjectState* GetState(PhysicsObjectID id) const noexcept;
    [[nodiscard]] const PhysicsObjectDesc* GetDesc(PhysicsObjectID id) const noexcept;
    [[nodiscard]] std::uint32_t ObjectCount() const noexcept;
    [[nodiscard]] HRESULT LastStepResult() const noexcept { return last_step_result_; }

    void Step(float fixed_delta_seconds) override;
    [[nodiscard]] RaycastHit Raycast(const Ray& ray, const QueryFilter& filter) const override;

private:
    PhysicsObjectRegistry registry_;
    DX12ComputePhysicsBackend backend_;
    HRESULT last_step_result_ = E_UNEXPECTED;
};

} // namespace XWe::Physics

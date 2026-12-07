#include "XWe/Engine.hpp"
#include "XWe/Gameplay/World.hpp"
#include "XWe/Physics/DX12ComputePhysicsBackend.hpp"

#include <Windows.h>
#include <filesystem>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
std::filesystem::path ExecutableDirectory() {
    wchar_t path[32768]{};
    const DWORD length = GetModuleFileNameW(nullptr, path, static_cast<DWORD>(std::size(path)));
    if (length == 0 || length >= std::size(path))
        throw std::runtime_error("Could not locate sandbox executable");
    return std::filesystem::path(path).parent_path();
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show_command) {
    try {
        XWe::Physics::PhysicsObjectRegistry world;
        XWe::Gameplay::World entities;
        std::vector<XWe::Physics::PhysicsObjectLink> links;
        XWe::Physics::DX12ComputePhysicsBackend physics;
        float accumulator = 0.0f;
        constexpr float fixed_dt = 1.0f / 60.0f;

        XWe::EngineConfig config;
        config.window_title = L"FX3 0.5.1 - Compute Physics Sandbox";
        config.callbacks.on_initialize = [&](ID3D12Device* device) {
            const auto shader = ExecutableDirectory() / L"shaders" / L"physics_integrate.dxil";
            const HRESULT hr = physics.Initialize(device, shader);
            if (FAILED(hr))
                throw std::runtime_error("Failed to initialize DX12 compute physics PSO");

            XWe::Physics::PhysicsObjectDesc ground;
            ground.shape = XWe::Physics::PhysicsShapeType::Plane;
            ground.motion_type = XWe::Physics::PhysicsMotionType::Static;
            ground.mass = 0.0f;
            ground.transform.position = {0.0f, 0.0f, 0.0f};
            const auto ground_id = world.Create(ground);
            const auto ground_entity = entities.CreateEntity();
            entities.Emplace<XWe::Gameplay::Transform>(ground_entity, ground.transform);
            entities.Emplace<XWe::Physics::PhysicsObjectLink>(ground_entity,
                XWe::Physics::PhysicsObjectLink{ground_entity, ground_id});
            links.push_back({ground_entity, ground_id});

            for (int i = 0; i < 8; ++i) {
                XWe::Physics::PhysicsObjectDesc ball;
                ball.shape = XWe::Physics::PhysicsShapeType::Sphere;
                ball.motion_type = XWe::Physics::PhysicsMotionType::Dynamic;
                ball.mass = 1.0f;
                ball.dimensions = {0.45f, 0.45f, 0.45f};
                ball.restitution = 0.25f;
                ball.friction = 0.6f;
                ball.transform.position = {static_cast<float>(i % 4) * 1.1f - 1.65f,
                    1.0f + static_cast<float>(i / 4) * 1.2f, 0.0f};
                const auto body_id = world.Create(ball);
                const auto entity = entities.CreateEntity();
                entities.Emplace<XWe::Gameplay::Transform>(entity, ball.transform);
                entities.Emplace<XWe::Physics::PhysicsObjectLink>(entity,
                    XWe::Physics::PhysicsObjectLink{entity, body_id});
                links.push_back({entity, body_id});
            }
        };
        config.callbacks.on_update = [&](float frame_dt, const XWe::Input::GameplayInputFrame& input) {
            accumulator += frame_dt;
            const float horizontal = input.Get(XWe::Input::GameplayAction::MoveRight).held
                - input.Get(XWe::Input::GameplayAction::MoveLeft).held;
            // Prototype keyboard drive: apply a small lateral velocity to the first dynamic slot.
            if (auto* state = world.GetState({1, 1}))
                state->linear_velocity.x = horizontal * 2.5f;

            int steps = 0;
            while (accumulator >= fixed_dt && steps < 4) {
                const HRESULT hr = physics.Step(world, fixed_dt);
                if (FAILED(hr)) {
                    OutputDebugStringA("[PhysicsSandbox] GPU simulation step failed.\n");
                    accumulator = 0.0f;
                    break;
                }
                accumulator -= fixed_dt;
                ++steps;
            }
            if (steps == 4 && accumulator > fixed_dt) accumulator = fixed_dt;
            for (const auto& link : links) {
                const auto* state = world.GetState(link.physics_object);
                auto* transform = entities.Get<XWe::Gameplay::Transform>(link.entity);
                if (state && transform) transform->position = state->position;
            }
        };
        config.callbacks.on_shutdown = [&] { physics.Shutdown(); };

        XWe::Engine engine(config);
        return engine.Run(instance, show_command);
    } catch (const std::exception& error) {
        MessageBoxA(nullptr, error.what(), "FX3 Physics Sandbox", MB_OK | MB_ICONERROR);
        return 1;
    }
}

#pragma once
#include "Engine/Entity/EntityStore.h"
#include "Entities/TestPlayerEntity.h"
#include "GpuInterface/GpuInterface.h"
#include "GpuInterface/VkGpuInterface.h"

#include <SDL3/SDL_vulkan.h>
#include "Time/Duration.h"
#include "vulkan/vulkan.hpp"

#include "Renderer/Renderer.h"
#include "Engine/Entity/EntityWorld.h"
#include "Engine/Entity/Systems/TestMotionSystem.h"

#include "Engine/Input/InputHistory.h"

#include "ClientDLL.h"

namespace KE
{
class CLIENT_DLL_API Client
{
  public:
    Client() {};

    int Initialise();

    void Frame();

    void Tick();

    void Main();

    EntityWorld entityWorld;

    SDL_Window* window = nullptr;
    float yaw = 0, pitch = 0;
    KE::Duration lastTime;
    KE::View view = KE::View{.hFov = 90.f};
    InputHistory inputHistory;

    Entity::EntityStore<Entity::TestPlayerEntity>* player = nullptr;

    KE::R::Renderer renderer;
    KE::Duration lastTickTime;
    KE::Entity::TestMotionSystem testSys;

    IGpuInterface*    GpuInterface = new KE::VkGpuInterface();
    vk::CommandPool   commandPool;
    vk::CommandBuffer commandBuffer;
    // Frames run on the main thread, so while we have three paths, only the "external threads need mentioning
    //
    // This is where client prediction runs. Moving it to a thread drastically boosts frametime consistency.
    // std::thread Prediction;
    // This is where world state calculations run. It runs async to frames and prediction, like in Valve's CS2,
    // except there all calculations (world state and pred) run on the main thread. std::thread WorldState;
};



} // namespace KE
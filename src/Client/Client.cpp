#include "Client.h"
#include "Engine/Entity/EntityFactory.h"
#include "Entities/TestDecorationEntity.h"
#include "Frame/Frame.h"

#include "Base/Time/LoopRateLimiter.h"

#include "../GpuInterface/Types/Swapchain.h"

#include "../GpuInterface/Functions/TransitionBarrier.h"

#include "../GpuInterface/Types/DeviceManager.h"

#include "../GpuInterface/Types/SwapchainOutput.h"
#include "../GpuInterface/Types/TaskGraph.h"
#include "../GpuInterface/Types/TaskNodes/StageBarrier.h"
#include "../GpuInterface/Types/TaskNodes/SubmitAndPresent.h"
#include "Renderer/Renderer.h"
#include "../Renderer/Types/TaskNodes/RenderTriangle.h"
#include "GpuInterface/Types/ResourceSet.h"
#include "GpuInterface/VkGpuInterface.h"
#include "Renderer/Types/EntityComponents/StaticMeshComponent.h"
#include "Time/Clocks.h"

#include "Client/Entities/EntityRegistration.h"
#include "Base/Util/Interpolator.h"

#include <print>

VULKAN_HPP_DEFAULT_DISPATCH_LOADER_DYNAMIC_STORAGE;

KE::LoopRateLimiter fps_limiter = KE::LoopRateLimiter(90.f);
KE::Entity::TestDecorationEntity* testEnt2;


namespace KE
{
int Client::Initialise()
{
    if (!SDL_Init(SDL_INIT_VIDEO)) //SDL3 returns bool, not an int error code
    {
        printf("SDL initialization failed: %s\n", SDL_GetError());
        return 1;
    }

    window = SDL_CreateWindow("My SDL Window",  // Window title
                              800,              // Width
                              600,              // Height
                              SDL_WINDOW_VULKAN // Flags
    );

    if (!window)
    {
        printf("SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    
    renderer.Init(window);
    SetupClientWorld(entityWorld, renderer, testSys);
    return 0;
}
void Client::Frame()
{
    std::cout << f32(KE::GlobalClock::QueryGlobalTime()) << std::endl;
    fps_limiter.Sleep();

    auto time = KE::GlobalClock::QueryGlobalTime();

    if(lastTickTime.nanos == 0)
        lastTickTime = time - 100ms;

    

    while(time - lastTickTime  >= 100ms)
    {
        auto tickTime = lastTickTime + 100ms;
        testSys.Execute(tickTime);
        entityWorld.Capture(tickTime);
        lastTickTime = tickTime;
    }

    entityWorld.Present(time - 100ms);
    renderer.Draw();
}

void Client::Tick() {}

void Client::Main()
{
    
    bool            isRunning = true;

    VK::TaskGraph taskGraph;

    entityWorld.AddEntity<Entity::TestDecorationEntity>();

    while (isRunning)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                isRunning = false;
            }
        }
        Frame();
    }
}
} // namespace KE
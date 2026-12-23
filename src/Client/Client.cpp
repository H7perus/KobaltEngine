#include "Client.h"
#include "ClientTick/ClientTickTask.h"
#include "Entities/TestDecorationEntity.h"

#include "Base/Time/LoopRateLimiter.h"

#include "Renderer/Renderer.h"
#include "SDL3/SDL_mouse.h"
#include "Time/Clocks.h"

#include "Base/Threading/Thread.h"

#include "Client/Entities/EntityRegistration.h"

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

    entityWorld.Present(time - 110ms);

    std::vector<InputSegment> inputs;

    inputHistory.Query(lastTime, time, inputs);

    lastTime = time;

    glm::ivec2 combined(0);

    for(auto& segment : inputs)
    {
        combined += segment.mouseDelta;
    }

    yaw += combined.x * 0.05;
    pitch += combined.y * 0.05;

    pitch = std::clamp(pitch, -89.f, 89.f);

    view.SetAnglesEuler(yaw, pitch);

    view.origin = -view.forward * 5.f;

    glm::mat4 identity =
        view.GetProjectionRotationMatrix(0.01);
    renderer.UpdateView(view);
    renderer.Draw();
}

void Client::Tick() {}

void Client::Main()
{
    
    bool            isRunning = true;

    VK::TaskGraph taskGraph;

    entityWorld.AddEntity<Entity::TestDecorationEntity>();

    std::cout << "This Thread: " << Thread::This().name << std::endl;

    SDL_SetWindowRelativeMouseMode(window, true);

    Thread tickThread("ClientTick", std::make_unique<ClientTickTask>(entityWorld, testSys));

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
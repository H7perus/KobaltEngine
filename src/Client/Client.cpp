#include "Client.h"
#include "ClientTick/ClientTickTask.h"
#include "Engine/Entity/EntityStore.h"
#include "Engine/Entity/Systems/TestPlayerSystem.h"
#include "Engine/Load/ModelLoad.h"
#include "Entities/TestDecorationEntity.h"

#include "Base/Time/LoopRateLimiter.h"

#include "Entities/TestPlayerEntity.h"
#include "Renderer/Renderer.h"
#include "SDL3/SDL_mouse.h"
#include "SDL3/SDL_scancode.h"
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
                              1600,             // Width
                              900,              // Height
                              SDL_WINDOW_VULKAN // Flags
    );

    if (!window)
    {
        printf("SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    
    renderer.Init(window);
    SetupClientWorld(entityWorld, renderer);

    //Yes, we are loading it twice rn. Again, just testing. This will all be easier, once we have a format.
    if (auto map = LoadGLTFAsRenderMesh("../../../../../assets/testscenes/greyboxYup.gltf"))
        entityWorld.collision = std::make_shared<const TraceMesh>(BuildTraceMesh(*map));

    return 0;
}
void Client::Frame()
{
    std::cout << f32(KE::GlobalClock::QueryGlobalTime()) << std::endl;
    fps_limiter.Sleep();


    auto time = KE::GlobalClock::QueryGlobalTime();

    entityWorld.Present(time - 35ms);
    
    Entity::EntityStoreBase::EntitySampleInfo sampleInfo = player->GetPresentInfo();

    auto& dstState = player->history[sampleInfo.dstIndex].state;

    std::vector<InputSegment> inputs;

    inputHistory.Query(sampleInfo.dstTime, time, inputs);

    lastTime = time;

    glm::ivec2 combined(0);

    for(auto& segment : inputs)
    {
        combined += segment.mouseDelta;
    }

    auto& forward = dstState.playerComponent.view.forward;
    auto& up = dstState.playerComponent.view.up;

    yaw = glm::degrees(atan2(forward.y, forward.x));
    pitch = glm::degrees(asin(forward.z));

    yaw -= combined.x * 0.05;
    pitch -= combined.y * 0.05;

    pitch = std::clamp(pitch, -89.f, 89.f);

    view.SetAnglesEuler(yaw, pitch);

    view.origin = player->GetPresented().transform_.position_ + glm::dvec3(0, 0, 64 * 0.025);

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

    entityWorld.AddEntity<Entity::TestPlayerEntity>();

    player = static_cast<Entity::EntityStore<Entity::TestPlayerEntity>*>(entityWorld.entities[1].get());


    player->GetEntity().transform_.position_.z = 1.5;

    std::cout << "This Thread: " << Thread::This().name << std::endl;

    SDL_SetWindowRelativeMouseMode(window, true);

    Thread tickThread("ClientTick", std::make_unique<ClientTickTask>(entityWorld, inputHistory));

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
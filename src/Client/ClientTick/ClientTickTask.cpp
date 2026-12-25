#include "ClientTickTask.h"
#include "Time/Clocks.h"

#include "Client/Entities/EntityRegistration.h"

#include <memory>
#include <stop_token>

namespace KE
{
ClientTickTask::ClientTickTask(EntityWorld& entityWorld, Entity::TestMotionSystem& testSys)
    : entityWorld(entityWorld), testSys(testSys)
{
    for(auto& ent : entityWorld.entities)
    {
        if(ent->GetEntity().GetTypeID() == Entity::TestPlayerEntity::GetStaticTypeID())
        {
            player = static_cast<Entity::TestPlayerEntity*>(&ent->GetEntity());
        }
    }
}

void ClientTickTask::Execute(std::stop_token stop)
{
    rateLimiter.Sleep();

    //this is fucked up and wrong. We should not be using this, but I suppose its fine for now.
    auto time = GlobalClock::QueryGlobalTime();

    RunSystems(entityWorld, time);
    entityWorld.Capture(time);
}
} // namespace KE
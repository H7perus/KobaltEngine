#include "ClientTickTask.h"
#include "Engine/Input/InputHistory.h"
#include "Time/Clocks.h"

#include "Client/Entities/EntityRegistration.h"

#include <memory>
#include <stop_token>

namespace KE
{
ClientTickTask::ClientTickTask(EntityWorld& entityWorld, InputHistory& inputHistory)
    : entityWorld(entityWorld), inputHistory(inputHistory)
{
    for (auto& ent : entityWorld.entities)
    {
        if (ent->GetEntity().GetTypeID() == Entity::TestPlayerEntity::GetStaticTypeID())
        {
            player = static_cast<Entity::TestPlayerEntity*>(&ent->GetEntity());
        }
    }

    lastTime = GlobalClock::QueryGlobalTime();
}

void ClientTickTask::Execute(std::stop_token stop)
{
    rateLimiter.Sleep();

    // this is fucked up and wrong. We should not be using this, but I suppose its fine for now.
    
    Globals globals;
    globals.endTime = GlobalClock::QueryGlobalTime();
    globals.dt      = globals.endTime - lastTime;
    globals.collision = entityWorld.collision.get();
    inputHistory.Query(lastTime, globals.endTime, globals.inputs);
    lastTime = globals.endTime;

    RunSystems(entityWorld, globals);
    entityWorld.Capture(globals.endTime);
}
} // namespace KE
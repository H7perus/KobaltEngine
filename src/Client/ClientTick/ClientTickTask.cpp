#include "ClientTickTask.h"
#include "Time/Clocks.h"
#include <stop_token>

namespace KE
{
ClientTickTask::ClientTickTask(EntityWorld& entityWorld, Entity::TestMotionSystem& testSys)
    : entityWorld(entityWorld), testSys(testSys)
{
}

void ClientTickTask::Execute(std::stop_token stop)
{
    rateLimiter.Sleep();

    //this is fucked up and wrong. We should not be using this, but I suppose its fine for now.
    auto time = GlobalClock::QueryGlobalTime();

    testSys.Execute(time);
    entityWorld.Capture(time);
}
} // namespace KE
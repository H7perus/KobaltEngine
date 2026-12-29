#pragma once

#include "Base/Threading/IThreadTask.h"

#include "Base/Time/LoopRateLimiter.h"
#include "Engine/Entity/EntityWorld.h"
#include "Engine/Entity/Systems/TestMotionSystem.h"
#include "Client/Entities/TestPlayerEntity.h"
#include "Engine/Input/InputHistory.h"

#include <stop_token>

namespace KE
{
    class ClientTickTask : public IThreadTask
    {
        EntityWorld&              entityWorld;
        Entity::TestPlayerEntity* player;
        
        InputHistory& inputHistory;

        Duration lastTime;

        LoopRateLimiter rateLimiter = LoopRateLimiter(10);

      public:
        ClientTickTask(EntityWorld& entityWorld, InputHistory& inputHistory);
        ~ClientTickTask() override = default;
        void Execute(std::stop_token stop) override;
    };
}
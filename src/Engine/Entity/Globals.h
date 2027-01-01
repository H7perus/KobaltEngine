#pragma once


#include "Engine/Input/InputSegment.h"
#include "Engine/Trace/TraceScene.h"
#include "Time/Duration.h"

#include <vector>
namespace KE
{
    struct Globals
    {
        Duration endTime;
        Duration dt;
        std::vector<InputSegment> inputs;
        const TraceMesh* collision = nullptr;
    };
}
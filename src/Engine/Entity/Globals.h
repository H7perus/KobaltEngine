#pragma once


#include "Engine/Input/InputSegment.h"
#include "Time/Duration.h"

#include <vector>
namespace KE
{
    struct Globals
    {
        Duration endTime;
        Duration dt;
        std::vector<InputSegment> inputs;
    };
}
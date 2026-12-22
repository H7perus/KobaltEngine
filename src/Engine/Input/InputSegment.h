#pragma once
#include "SDL3/SDL_scancode.h"
#include "glm/glm.hpp"
#include "Base/Time/Duration.h"

#include "Base/Include/BasicTypeAliases.h"

#include <bitset>

namespace KE 
{
struct InputSegment
{
	glm::ivec2 mouseDelta = glm::ivec2(0);
	i16 mouseScroll = 0;
	u8 mouseButtons = 0;
	std::bitset<SDL_SCANCODE_COUNT> keyboardButtons;

	//This assumes that all button changes occur at the end of the segment
	//while mouse movement occurs over it. I.e. the order is
	//mouse movement -> buttons.
	Duration endTime;
};
}
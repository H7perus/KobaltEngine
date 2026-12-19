#pragma once
#include <cstdint>
#include <chrono>
#include <thread>

#include "Duration.h"
#include "Clocks.h"

#include "BasicTypeAliases.h"

//to enforce nanoseconds for timekeeping and make it easy. Float time is so 2004

namespace KE
{

	// GLOBAL CLOCK

	Duration GlobalClock::QueryGlobalTime()
	{
		return Duration(std::chrono::steady_clock::now() - launchTime_);
	}

	std::chrono::steady_clock::time_point GlobalClock::launchTime_ = std::chrono::steady_clock::now();


	// LOCAL CLOCK

	LocalClock::LocalClock()
	{
		Reset();
	}

	void LocalClock::Reset()
	{
		launchTime_ = std::chrono::steady_clock::now();
	}

	Duration LocalClock::QueryTime()
	{
		return Duration((std::chrono::steady_clock::now() - launchTime_).count());
	}

}
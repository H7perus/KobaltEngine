#pragma once

#include "InputSegment.h"


#include "EngineDLL.h"
#include "SDL3/SDL_events.h"
#include <array>
#include <atomic>
#include <vector>


namespace KE
{

class ENGINE_DLL_API InputHistory
{

    static constexpr u32 size = 4096;

  public:
    InputHistory();
    ~InputHistory();

    InputHistory(const InputHistory&)            = delete;
    InputHistory& operator=(const InputHistory&) = delete;

    // Excludes "from", but includes "to", i.e. only entries *after* from count and including the end time.
    void Query(Duration from, Duration to, std::vector<InputSegment>& out) const;


  private:
    std::array<InputSegment, size> entries;
    InputSegment                   current;
    std::atomic<u32>               written = size - 1;

    static bool SDLCALL OnInput(void* userdata, SDL_Event* event);
};
} // namespace KE
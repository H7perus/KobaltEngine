#include "InputHistory.h"
#include "Base/Time/Clocks.h"
#include "InputSegment.h"
#include "SDL3/SDL_events.h"
#include <algorithm>
#include <atomic>


namespace KE
{
InputHistory::InputHistory()
{
    SDL_AddEventWatch(OnInput, this);
}
InputHistory::~InputHistory()
{
    SDL_RemoveEventWatch(OnInput, this);
}

void InputHistory::Query(Duration from, Duration to, std::vector<InputSegment>& out) const
{
    out.clear();

    u32 last  = written.load(std::memory_order_acquire);
    u32 steps = 0;

    // Go back until we are in the period we care about
    while (entries[last].endTime > to && steps < size / 2)
    {
        last = (last + size - 1) % size;
        steps++;
    }
    // then walk back to the first relevant entry
    u32 first = last;
    while (entries[first].endTime > from && steps < size / 2)
    {
        first = (first + size - 1) % size;
        steps++;
    }


    out.push_back(entries[first]);
    out.back().mouseDelta  = glm::ivec2(0);
    out.back().mouseScroll = 0;
    out.back().endTime     = from;

    for (int i = first; i != last;)
    {
        // first one gets ignored, as its already covered by entries[first] further up
        i = (i + 1) % size;

        const InputSegment& entry       = entries[i];
        InputSegment&       backSegment = out.back();


        // Event lasts at least this long anyway.
        backSegment.endTime = entry.endTime;

        // Collapse if no button state changed
        if (entry.mouseButtons == backSegment.mouseButtons && entry.keyboardButtons == backSegment.keyboardButtons)
        {
            backSegment.mouseDelta += entry.mouseDelta;
            backSegment.mouseScroll += entry.mouseScroll;
        }
        else
        {
            out.push_back(entry);
        }
    }
}

bool SDLCALL InputHistory::OnInput(void* userdata, SDL_Event* event)
{
    auto time = KE::GlobalClock::QueryGlobalTime();

    auto& self    = *static_cast<InputHistory*>(userdata);
    auto& current = self.current;

    current.mouseDelta  = glm::ivec2(0);
    current.mouseScroll = 0;

    switch (event->type)
    {
    case SDL_EVENT_MOUSE_MOTION:
        current.mouseDelta = glm::ivec2(event->motion.xrel, event->motion.yrel);
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        current.mouseScroll = event->wheel.integer_y;
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        current.mouseButtons |= SDL_BUTTON_MASK(event->button.button);
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        current.mouseButtons &= ~SDL_BUTTON_MASK(event->button.button);
        break;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        if (event->key.repeat)
            return true;
        current.keyboardButtons.set(event->key.scancode, event->key.down);
        break;
    default:
        return true; // not input, don't record
    }

    // prevents rewriting history. Could technically sometimes lead to misordering.
    // with inputs arriving at roughly the same time, it is a toss up either way,
    // so it doesn't matter.
    current.endTime = std::max(time, current.endTime + Duration(1));

    u64 curr           = (self.written.load(std::memory_order_relaxed) + 1) % size;
    self.entries[curr] = current;
    self.written.store(curr, std::memory_order_release);

    return true;
}

} // namespace KE
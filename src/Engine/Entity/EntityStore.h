#pragma once

#include "Entity.h"
#include "EntityState.h"

#include "Base/Time/Duration.h"

#include <concepts>
#include <vector>
#include <atomic>

namespace KE::Entity
{

class EntityStoreBase
{
  public:
    virtual ~EntityStoreBase() = default;

    virtual void Capture(Duration time) = 0;
    virtual State<Entity> Sample(Duration time) const = 0;
    virtual void Present(Duration time) = 0;

    virtual Entity& GetEntity() = 0;
    virtual const State<Entity>& GetPresented() = 0;
};


template <std::derived_from<KE::Entity::Entity> T>
class EntityStore : public EntityStoreBase
{
    struct HistoryEntry
    {
        Duration time;
        State<T> state;
    };

  public:
    T                         entity;
    State<T>                  presentedState;
    std::vector<HistoryEntry> history;
    std::atomic<u32>          newestEntry = 0;
    u32                       histLength  = 0;

    explicit EntityStore(u32 historyLength)
    {
        histLength = historyLength;
        assert(histLength > 0);
        history.resize(histLength);
    }

    void Capture(KE::Duration time)
    {
      const u32 next = (newestEntry.load(std::memory_order_relaxed) + 1) % histLength;
      history[next].time = time;
      history[next].state.Capture(entity);
      newestEntry = (newestEntry + 1) % histLength;
    }

    State<Entity> Sample(Duration time) const override
    {
        return Sample<Entity>(time);
    };

    //Note to self: This syntax is a bit wild: Essentially, we also accept parents of T.
    template <class E> requires std::derived_from<T, E>
    State<E> Sample(Duration time) const
    {
        u32 newer = newestEntry;

        //TODO: For extrapolation, which protects against stutter from, e.g., long ticks, this would have to change
        if (time >= history[newer].time)
            return history[newer].state;

        //leaves one entry out, so that Capture has a safe slot to write into.
        //Purely hypothetically, Capture could be called multiple times while we run on one sample and overwrite.
        //For obvious reasons, this is extremely unlikely.
        for (u32 i = 1; i < histLength - 1; i++)
        {
            const u32 older = (newer + histLength - 1) % histLength;

            if (history[older].time == 0) // not written yet
                break;

            if (history[older].time <= time)
            {
                const float t = float(time - history[older].time) / float(history[newer].time - history[older].time);
                State<E>    out;
                lerp<State<E>>(out, history[older].state, history[newer].state, t);
                return out;
            }
            newer = older;
        }

        return history[newer].state;
    }
    /// NOTE: might be more optimal to create a Sample(out&, time), to avoid a pointless copy. Would be premature rn.
    void Present(Duration time) override
    {
        presentedState = Sample<T>(time);
    }

    T& GetEntity() override {return entity;};
    const State<T>& GetPresented() override {return presentedState;}
};
}
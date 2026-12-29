#pragma once

#include "Entity.h"
#include "EntityState.h"

#include "Base/Time/Duration.h"

#include <atomic>
#include <concepts>
#include <vector>


namespace KE::Entity
{

class EntityStoreBase
{


  public:
    struct EntitySampleInfo
    {
        Duration time     = 0;
        Duration srcTime  = 0;
        Duration dstTime  = 0;
        u32      srcIndex = 0;
        u32      dstIndex = 0;
    };

    virtual ~EntityStoreBase() = default;

    virtual void             Capture(Duration time)              = 0;
    virtual EntitySampleInfo Find(Duration time) const           = 0;
    virtual State<Entity>    Sample(Duration time) const         = 0;
    virtual State<Entity>    Sample(EntitySampleInfo info) const = 0;
    virtual void             Present(Duration time)              = 0;

    virtual Entity&              GetEntity()    = 0;
    virtual const State<Entity>& GetPresented() const = 0;
    virtual const EntitySampleInfo& GetPresentInfo() const = 0;
};

template <std::derived_from<KE::Entity::Entity> T> class EntityStore : public EntityStoreBase
{
    struct HistoryEntry
    {
        Duration time;
        State<T> state;
    };


  public:
    T                         entity;
    State<T>                  presentedState;
    EntitySampleInfo          presentInfo;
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
        const u32 next     = (newestEntry.load(std::memory_order_relaxed) + 1) % histLength;
        history[next].time = time;
        history[next].state.Capture(entity);
        newestEntry = (newestEntry + 1) % histLength;
    }

    EntitySampleInfo Find(Duration time) const
    {
        EntitySampleInfo sampleInfo;
        u32              newer = newestEntry;

        if (time >= history[newer].time)
        {
            sampleInfo.time     = time;
            sampleInfo.srcTime  = history[(newer + histLength - 1) % histLength].time;
            sampleInfo.srcIndex = (newer + histLength - 1) % histLength;

            sampleInfo.dstTime  = history[newer].time;
            sampleInfo.dstIndex = newer;

            if(!sampleInfo.srcTime)
            {
                sampleInfo.srcTime = sampleInfo.dstTime;
                sampleInfo.srcIndex = sampleInfo.dstIndex;
            }

            return sampleInfo;
        }
        // leaves one entry out, so that Capture has a safe slot to write into.
        // Purely hypothetically, Capture could be called multiple times while we run on one sample and overwrite.
        // For obvious reasons, this is extremely unlikely.
        for (u32 i = 1; i < histLength - 1; i++)
        {
            const u32 older = (newer + histLength - 1) % histLength;

            if (history[older].time == 0) // not written yet
                break;

            if (history[older].time <= time)
            {
                sampleInfo.time     = time;
                sampleInfo.srcTime  = history[older].time;
                sampleInfo.dstTime  = history[newer].time;
                sampleInfo.srcIndex = older;
                sampleInfo.dstIndex = newer;
                return sampleInfo;
            }
            newer = older;
        }

        sampleInfo.time    = time;
        sampleInfo.srcTime = sampleInfo.dstTime = history[newer].time;
        sampleInfo.srcIndex = sampleInfo.dstIndex = newer;
        return sampleInfo;
    }

    State<Entity> Sample(Duration time) const override
    {
        return Sample<Entity>(time);
    };

    State<Entity> Sample(EntitySampleInfo info) const override
    {
        return Sample<Entity>(info);
    };

    // Note to self: This syntax is a bit wild: Essentially, we also accept parents of T.
    template <class E>
        requires std::derived_from<T, E>
    State<E> Sample(Duration time) const
    {
        return Sample<E>(Find(time));
    }

    template <class E>
        requires std::derived_from<T, E>
    State<E> Sample(EntitySampleInfo sampleInfo) const
    {
        State<E> out;
        float t = 1; 
        
        if(sampleInfo.dstTime != sampleInfo.srcTime)
        {
            t = float(sampleInfo.time - sampleInfo.srcTime) / float(sampleInfo.dstTime - sampleInfo.srcTime);
        }
        lerp<State<E>>(out, history[sampleInfo.srcIndex].state, history[sampleInfo.dstIndex].state, t);
        return out;
    }

    /// NOTE: might be more optimal to create a Sample(out&, time), to avoid a pointless copy. Would be premature rn.
    void Present(Duration time) override
    {
        presentInfo = Find(time);
        presentedState = Sample<T>(presentInfo);
    }

    T& GetEntity() override
    {
        return entity;
    };
    const State<T>& GetPresented() const override
    {
        return presentedState;
    }

    const EntitySampleInfo& GetPresentInfo() const override
    {
        return presentInfo;
    }
};
} // namespace KE::Entity
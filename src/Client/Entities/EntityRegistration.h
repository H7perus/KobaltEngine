#pragma once

#include "Generated/ClientEntityHeaders.h"
#include "Generated/ClientSystemHeaders.h"
#include "Engine/Entity/EntityScan.h"
#include "Engine/Entity/EntityWorld.h"

namespace KE
{

// Custom systems are created and passed in by the host
consteval bool IsCustomSystem(std::meta::info system)
{
    for (auto a : annotations_of_with_type(system, ^^FrameSchedule))
        if (extract<FrameSchedule>(a) == FrameSchedule::Custom)
            return true;
    for (auto a : annotations_of_with_type(system, ^^TickSchedule))
        if (extract<TickSchedule>(a) == TickSchedule::Custom)
            return true;
    return false;
}


consteval void CollectSystemsIn(std::meta::info ns, std::vector<std::meta::info>& found)
{
    for (auto m : members_of(ns, std::meta::access_context::unchecked()))
    {
        if (is_namespace(m) && !is_namespace_alias(m))
            CollectSystemsIn(m, found);
        else if (is_type(m) && !is_type_alias(m) && is_class_type(m) && is_complete_type(m) &&
                 is_base_of_type(^^EntityWorldSystem, m) && !is_abstract_type(m) && !IsCustomSystem(m))
            found.push_back(m);
    }
}

template <std::meta::info... NS>
consteval std::vector<std::meta::info> CollectSystems()
{
    std::vector<std::meta::info> found;
    (CollectSystemsIn(NS, found), ...);
    return found;
}

inline constexpr auto scheduledSystems = std::define_static_array(CollectSystems<^^KE>());

template <class... Custom>
consteval std::vector<std::meta::info> CollectAllSystems()
{
    std::vector<std::meta::info> all;
    all.append_range(scheduledSystems);
    (all.push_back(^^Custom), ...);
    return all;
}

inline void RunSystems(EntityWorld& world, const Globals& globals)
{
    template for (constexpr std::size_t i : Indices<scheduledSystems.size()>())
    {
        using System = [:scheduledSystems[i]:];
        static_cast<System&>(*world.worldSystems[i]).Execute(globals);
    }
}

template <class... Custom>
inline constexpr auto allSystemTypes = std::define_static_array(CollectAllSystems<Custom...>());

template <class... Custom> void SetupClientWorld(EntityWorld& world, Custom&... custom)
{

    template for (constexpr auto system : scheduledSystems)
    {
        world.worldSystems.push_back(std::make_unique<typename [:system:]>());
        world.allSystems.push_back(world.worldSystems.back().get());
    }

    (world.allSystems.push_back(&custom), ...);

    RegisterEntitiesIn<^^KE::Entity, allSystemTypes<Custom...>>(world.entityFactory);
}
}
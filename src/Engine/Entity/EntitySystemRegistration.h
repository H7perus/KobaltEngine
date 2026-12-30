#pragma once
#include "Base/Util/IndicesArray.h"
#include "Entity.h"
#include "EntityStore.h"
#include "EntityWorldSystem.h"
#include <meta>

#include <utility>
#include <concepts>
#include <array>

namespace KE
{
template <class System, class T> void TryAddEntity(System& system, Entity::EntityStore<T>& store)
{

    if constexpr (requires { system.AddEntity(store); })
        system.AddEntity(store);

    // System cares about the actual player component! (for game logic)
    constexpr auto access = std::meta::access_context::unchecked();
    template for (constexpr auto m : std::define_static_array(nonstatic_data_members_of(^^T, access)))
    {
        if constexpr (!is_bit_field(m) && requires { system.AddEntity(store, store.entity.[:m:]); })
            system.AddEntity(store, store.entity.[:m:]);
    }

    // System cares ONLY about presented state! (e.g. for rendering)
    static constexpr auto fields = std::define_static_array(nonstatic_data_members_of(^^Entity::Fields<T>, access));
    template for (constexpr auto field : fields)
    {
        using C = [:type_of(field):];
        if constexpr (std::derived_from<C, IEntityComponent>)
        {
            const C Entity::State<T>::* full = &[:field:];
            Entity::StateMember<C>      member{static_cast<const C Entity::State<Entity::Entity>::*>(full)};

            if constexpr (requires { system.AddEntity(std::as_const(store), member); })
                system.AddEntity(std::as_const(store), member);
        }
    }
}



/// TODO: This needs reworking once we want to check for combos of components.
template <class T, const auto& Systems>
void AddToAllSystems(Entity::EntityStore<T>& entityStore, EntityWorldSystem* const* systems)
{
    template for (constexpr std::size_t i : Indices<Systems.size()>())
    {
        using S = [:Systems[i]:];
        TryAddEntity(static_cast<S&>(*systems[i]), entityStore);
    }
}

} // namespace KE
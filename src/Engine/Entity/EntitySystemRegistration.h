#pragma once
#include "Entity.h"
#include "EntityWorldSystem.h"
#include "EntityStore.h"
#include "Base/Util/IndicesArray.h"
#include <meta>

#include <array>

namespace KE
{
template <class System, class T> void TryAddEntity(System& system, Entity::EntityStore<T>& store)
{

    if constexpr (requires { system.AddEntity(store); })
        system.AddEntity(store);

    constexpr auto access = std::meta::access_context::unchecked();
    template for (constexpr auto m : std::define_static_array(nonstatic_data_members_of(^^T, access)))
    {
        if constexpr (!is_bit_field(m) && requires { system.AddEntity(store, store.entity.[:m:]); })
            system.AddEntity(store, store.entity.[:m:]);
    }
}


template<class T, class... Custom>
void AddToCustomSystems(Entity::EntityStore<T>& entityStore, EntityWorldSystem* const* custom)
{
    template for (constexpr std::size_t i : Indices<sizeof...(Custom)>())
    {
        using S = Custom...[i];
        TryAddEntity(static_cast<S&>(*custom[i]), entityStore);
    }
}

} // namespace KE
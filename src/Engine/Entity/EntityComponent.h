#pragma once


#include "TypeSystem/ReflectedType.h"

#include <functional>
#include <memory>

#include "EntityState.h"

#include "Base/Util/Interpolator.h"
#include "BasicTypeAliases.h"

namespace KE
{
class IEntityComponent : public IReflectedType
{
    u8 loadState_ = 0;


  public:
    IEntityComponent() = default;

    virtual void Initialise() = 0;
    virtual void Destroy()    = 0;
};

namespace Entity {
// Used to store a reference to the presented version of a component when the exacty entity type is unknown.
// Example: renderer gets told that an entity has a component it cares but about it does not know what
// It also does not give a shit anyway.
template <std::derived_from<IEntityComponent> C>
struct StateMember
{
    const C State<Entity>::* member = nullptr;

    const C& Get(const State<Entity>& state) const { return state.*member; }
};
}

struct ComponentKey
{
    u64 componentTypeID;

    ComponentKey(u64 componentTypeID) : componentTypeID(componentTypeID)
    {
    }
};

template<std::derived_from<IEntityComponent> T>
ComponentKey GetKey()
{
    return ComponentKey(T::GetStaticTypeID());
}


} // namespace KE

template <std::derived_from<KE::IEntityComponent> T>
class LinearInterp<T>
{
  public:
    static void Interpolate(T& out, const T& a, const T& b, const float t)
    {
        out = b;

        template for (constexpr auto member : KE::Entity::StateMembersOf(^^T))
        {
            if constexpr (!IsFlatMember(member))
                lerp(out.[:member:], a.[:member:], b.[:member:], t);
        }
    }
};

#define KE_ENTITYCOMPONENT(entityComponent) KE_REFLECT(entityComponent)
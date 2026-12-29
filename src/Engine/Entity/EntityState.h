#pragma once
#include "Entity.h"
#include <meta>
#include <vector>
#include <span>
#include <concepts>
#include "Base/Util/IndicesArray.h"
#include "Base/Util/Interpolator.h"

#include "StateAnnotations.h"


namespace KE::Entity
{

consteval bool IsStateMember(std::meta::info member)
{
    if (is_bit_field(member) || !has_identifier(member))
        return false;

    std::meta::info type = dealias(type_of(member));

    if (is_reference_type(type))
        return false;

    if (is_class_type(type) || is_enum_type(type))
        return annotations_of_with_type(type, ^^NotState).empty();

    return true;
}

consteval std::span<const std::meta::info> StateMembersOf(std::meta::info type)
{
    std::vector<std::meta::info> members;

    for (std::meta::info member :
         nonstatic_data_members_of(type, std::meta::access_context::unchecked()))
    {
        if (IsStateMember(member))
            members.push_back(member);
    }
    return std::define_static_array(members);
}


template <class T> struct FieldsImpl
{
    struct type;
    consteval
    {
        std::vector<std::meta::info> specs;

        for (std::meta::info member :
             StateMembersOf(^^T))
        {
            specs.push_back(data_member_spec(remove_const(type_of(member)),
                                            {.name = identifier_of(member)}));
        }

        define_aggregate(^^type, specs);
    }
};

template <class T> using Fields = typename FieldsImpl<T>::type;

consteval std::meta::info EntityBaseOf(std::meta::info entityType)
{
    for (std::meta::info base : bases_of(entityType, std::meta::access_context::unchecked()))
    {
        std::meta::info baseType = dealias(type_of(base));
        if (is_base_of_type(^^Entity, baseType))
            return baseType;
    }
    return ^^void; // no entity base: State<void> then fails the constraint below
}
template <std::derived_from<Entity> T>
void CopyEntityToState(const T& entity, Fields<T>& fields)
{
    //You might think: Why not the same list? Fields<T>'s member reflection, while equivalent to T's member reflection, is not "the same".
    constexpr auto src = StateMembersOf(^^T);
    constexpr auto dst = std::define_static_array(nonstatic_data_members_of(^^Fields<T>, std::meta::access_context::unchecked()));

    template for (constexpr std::size_t i : Indices<src.size()>())
    {
        fields.[:dst[i]:] = entity.[:src[i]:];
    }
}

template <std::derived_from<Entity> T>
void CopyStateToEntity(const Fields<T>& fields, T& entity)
{
    //You might think: Why not the same list? Fields<T>'s member reflection, while equivalent to T's member reflection, is not "the same".
    constexpr auto src = std::define_static_array(nonstatic_data_members_of(^^Fields<T>, std::meta::access_context::unchecked()));
    constexpr auto dst = StateMembersOf(^^T);

    template for (constexpr std::size_t i : Indices<src.size()>())
    {
        entity.[:dst[i]:] = fields.[:src[i]:];
    }
}

template <std::derived_from<Entity> T> struct State : State<typename[:EntityBaseOf(^^T):]>, Fields<T>
{
    using Base = State<typename[:EntityBaseOf(^^T):]>;
    void Capture(const T& entity)
    {
        Base::Capture(entity);
        CopyEntityToState(entity, static_cast<Fields<T>&>(*this));
    }

    void Restore(T& entity)
    {
        Base::Restore(entity);
        CopyStateToEntity(static_cast<Fields<T>&>(*this), entity);
    }
};

template <> struct State<Entity> : Fields<Entity>
{
    void Capture(const Entity& entity)
    {
        CopyEntityToState(entity, static_cast<Fields<Entity>&>(*this));
    }

    void Restore(Entity& entity)
    {
        CopyStateToEntity(static_cast<Fields<Entity>&>(*this), entity);
    }
};
} // namespace KE::Entity





consteval bool IsFlatMember(std::meta::info member)
{
    if (is_integral_type(dealias(type_of(member))) || is_enum_type(dealias(type_of(member))) || !annotations_of_with_type(member, ^^KE::Entity::Flat).empty())
        return true;
    return false;
}

template<class T>
class LinearInterp<KE::Entity::State<T>>
{   using S = KE::Entity::State<T>;
    public:
    static void Interpolate(S& out, const S& a, const S& b, const float t)
    {
        if constexpr (!std::same_as<T, KE::Entity::Entity>)
            LinearInterp<typename S::Base>::Interpolate(out, a, b, t);

        constexpr auto entityMembers = KE::Entity::StateMembersOf(^^T);
        constexpr auto stateMembers = std::define_static_array(nonstatic_data_members_of(
            ^^KE::Entity::Fields<T>, std::meta::access_context::unchecked()));


        template for (constexpr std::size_t i : Indices<entityMembers.size()>())
        {
            if constexpr (IsFlatMember(entityMembers[i]))
                out.[:stateMembers[i]:] = b.[:stateMembers[i]:];
            else
                lerp(out.[:stateMembers[i]:], a.[:stateMembers[i]:], b.[:stateMembers[i]:], t);
        }
    }
};
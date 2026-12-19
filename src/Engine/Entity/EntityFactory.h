#pragma once

#include "BasicTypeAliases.h"
#include "Engine/Entity/Entity.h"
#include "Engine/Entity/EntityComponent.h"
#include "EntityStore.h"
#include "EntitySystemRegistration.h"

#include "EngineDLL.h"
#include "EntityWorldSystem.h"
#include "TypeSystem/ReflectedType.h"
#include "Util/FNV1a.h"

#include <memory>
#include <type_traits>
#include <concepts>
#include <functional>
#include <stdexcept>
#include <string>
#include <cstring>

namespace KE
{
using ComponentCreator = std::function<std::shared_ptr<IEntityComponent>()>;


struct EntityTypeDescriptor
{
    u64                       classID; // FNV1aTo64(identifier_of(^^T)), persisted / networked
    const char*               className;
    std::unique_ptr<Entity::EntityStoreBase> (*create)();
    void (*addToSystems)(Entity::EntityStoreBase&, EntityWorldSystem* const* custom);
};

constexpr u32 STANDARD_HIST_LENGTH = 20;

class ENGINE_DLL_API EntityFactory
{
  public:
    template<std::derived_from<KE::Entity::Entity> T, class... Custom>
    void Register()
    {
        static_assert(!std::is_abstract<T>(), "Forgot a KE_REFLECT() or to mark the class as intermediate?");

        constexpr auto hash = FNV1aTo64(std::meta::identifier_of(^^T));

        EntityTypeDescriptor descriptor
        {
            .classID = hash,
            .className = std::define_static_string(std::meta::identifier_of(^^T)),
            .create = []() -> std::unique_ptr<Entity::EntityStoreBase>
            { 
                std::unique_ptr<Entity::EntityStoreBase> ent = std::make_unique<Entity::EntityStore<T>>(STANDARD_HIST_LENGTH);
                ent->GetEntity().classID_ = hash;
                
                return ent;
            },
            .addToSystems = [](Entity::EntityStoreBase& e, EntityWorldSystem* const* custom)
            {
                AddToCustomSystems<T, Custom...>(static_cast<Entity::EntityStore<T>&>(e), custom);
            }
        };

        auto [it, inserted] = entityDescriptors.emplace(hash, descriptor);
        if (!inserted && std::strcmp(it->second.className, descriptor.className) != 0)
            throw std::invalid_argument("Entity Name already exists!!!");
    }

    void AddToSystems(Entity::EntityStoreBase& entityStore, EntityWorldSystem* const* custom)
    {
        entityDescriptors.at(entityStore.GetEntity().classID_).addToSystems(entityStore, custom);
    }

    template<std::derived_from<KE::Entity::Entity> T>
    std::unique_ptr<Entity::EntityStoreBase> Create()
    {
        constexpr auto hash = FNV1aTo64(std::meta::identifier_of(^^T));

        return Create(hash);
    }

    std::unique_ptr<Entity::EntityStoreBase> Create(u64 hash)
    {
        if (!entityDescriptors.contains(hash))
        {
            throw std::logic_error("Entity does not exist!");
        }
        return entityDescriptors.at(hash).create();
    }

  private:
    std::unordered_map<u64, EntityTypeDescriptor, IdentityHash>  entityDescriptors;
};
} // namespace KE

#define KE_ENTITYARCHETYPE(entityType, components)                                                                     \
    KE::EntityKey entityType##Key = KE::EntityFactory::RegisterEntityArchetype(#entityType, components);

#define KE_REGISTERCOMPONENT(componentType) \
    KE::ComponentKey componentType##Key = KE::EntityFactory::RegisterComponentType<componentType>(#componentType);

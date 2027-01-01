#pragma once

#include "Engine/Entity/Entity.h"
#include "Engine/Entity/EntityComponent.h"
#include "Engine/Entity/EntityFactory.h"
#include "Engine/Entity/EntityWorldSystem.h"
#include "Engine/Trace/TraceScene.h"
#include "EngineDLL.h"
#include "EntityStore.h"
#include "Util/FNV1a.h"
#include "EntityScan.h"

#include <concepts>


namespace KE
{



class ENGINE_DLL_API EntityWorld : public IReflectedType
{
    KE_REFLECT(EntityWorld)
    u64 incrementingID_ = 1;

    
  public:
    KE::EntityFactory entityFactory;

    ///TEMPORARY:
    std::shared_ptr<const TraceMesh> collision;

    EntityWorld();
    ~EntityWorld() = default;

    void Capture(KE::Duration time)
    {
        for(auto& store : entities)
        {
            store->Capture(time);
        }
    }
    
    void Present(KE::Duration time)
    {
        for(auto& store : entities)
        {
            store->Present(time);
        }
    }

    template<std::derived_from<Entity::Entity> T>
    T& AddEntity()
    {
        return static_cast<T&>(AddEntity(FNV1aTo64(std::meta::identifier_of(^^T))));
    }

    Entity::Entity& AddEntity(u64 entityTypeID);

    Entity::Entity& AddEntityWithID(u64 entityTypeID, u64 entityID);
    
    template <std::derived_from<IEntityComponent> T> 
    void AddComponentToEntity(std::shared_ptr<Entity::Entity>& entity)
    {
        // entity->components_.push_back(std::make_shared<T>());

        // for (std::shared_ptr<EntityWorldSystem> worldSystem : worldSystems)
        // {
        //     worldSystem->RegisterComponent(entity, entity->components_.back());
        // }
    }


    std::vector<std::unique_ptr<EntityWorldSystem>> worldSystems;
    // scanned systems + custom ones.
    std::vector<EntityWorldSystem*> allSystems;
    std::vector<std::unique_ptr<Entity::EntityStoreBase>>    entities;
};

template<class... Custom>
void SetupWorld(EntityWorld& world, Custom&... custom)
{
    world.allSystems = { &custom... };
    RegisterEntitiesIn<^^KE::Entity, Custom...>(world.entityFactory);
    // scheduled systems: scanned and created here as well
}

} // namespace KE
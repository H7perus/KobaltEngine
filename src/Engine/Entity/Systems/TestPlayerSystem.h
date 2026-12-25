#pragma once

#include "Engine/Entity/Components/PlayerComponent.h"
#include "Engine/Entity/EntityStore.h"
#include "Engine/Entity/EntityWorldSystem.h"
#include "System/System.h"

namespace KE::Entity
{

    class TestPlayerSystem : public EntityWorldSystem
    {
        KE_REFLECT(TestPlayerSystem)

        EntityStoreBase* ent = nullptr;
        PlayerComponent* playerComp = nullptr;

        public:
        void AddEntity(EntityStoreBase& store, PlayerComponent& playerComp)
        {
            ent = &store;
            this->playerComp = &playerComp;
        }

        void Execute(float time)
        {
            ent->GetEntity().transform_.position_ += playerComp->inputState.y * playerComp->view.forward;
            ent->GetEntity().transform_.position_ += playerComp->inputState.x * glm::cross(playerComp->view.forward, playerComp->view.up);
        }
    };
}
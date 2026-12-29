#pragma once

#include "Engine/Entity/Components/PlayerComponent.h"
#include "Engine/Entity/EntityStore.h"
#include "Engine/Entity/Globals.h"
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

        void Execute(const Globals& globals)
        {
            float speed = 10;

            auto& forward = playerComp->view.forward;
            auto& up = playerComp->view.up;

            glm::ivec2 accumMouse(0);

            for(auto& input : globals.inputs)
            {
                accumMouse += input.mouseDelta;
            }


            float yaw = glm::degrees(atan2(forward.y, forward.x));
            float pitch = glm::degrees(asin(forward.z));

            yaw -= accumMouse.x * 0.05;
            pitch -= accumMouse.y * 0.05;

            pitch = std::clamp(pitch, -89.f, 89.f);

            playerComp->view.SetAnglesEuler(yaw, pitch);

            const auto& keys = globals.inputs.back().keyboardButtons;

            playerComp->inputState = glm::vec2(float(keys[SDL_SCANCODE_D]) - float(keys[SDL_SCANCODE_A]),
                                               float(keys[SDL_SCANCODE_W]) - float(keys[SDL_SCANCODE_S]));

            ent->GetEntity().transform_.position_ += speed * playerComp->inputState.y * playerComp->view.forward * float(globals.dt);
            ent->GetEntity().transform_.position_ += speed * playerComp->inputState.x * glm::cross(playerComp->view.forward, playerComp->view.up) * float(globals.dt);
        }
    };
}
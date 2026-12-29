#pragma once

#include "Engine/Entity/EntityStore.h"
#include "Engine/Entity/EntityWorldSystem.h"
#include "Engine/Entity/Globals.h"
#include "System/System.h"

namespace KE::Entity
{

    class TestMotionSystem : public EntityWorldSystem
    {
        KE_REFLECT(TestMotionSystem)

        EntityStoreBase* ent = nullptr;

        public:
        void AddEntity(EntityStoreBase& store)
        {
            ent = &store;
        }

        void Execute(const Globals& globals)
        {
            //Transform& transform  = ent->GetEntity().transform_;
            //transform.position_.z = sin(time * 3);

            // glm::mat3 m = glm::mat3_cast(glm::angleAxis(float(sin(time) * 3), glm::vec3(0, 1, 0)));
            // m[1] *= 2.f;
            // transform.localTransform_ = m;
        }
    };
}
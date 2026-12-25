#pragma once


#include "Engine/Entity/EntityComponent.h"
#include "Engine/Entity/StateAnnotations.h"

#include "Engine/General/View.h"
namespace KE
{
class[[= KE::Entity::NotState{}]] PlayerComponent : public IEntityComponent
{
    KE_ENTITYCOMPONENT(PlayerComponent)

  public:
    void Initialise() override
    {
    }
    void Destroy() override
    {
    }

    View      view;
    glm::vec2 inputState;
};
} // namespace KE
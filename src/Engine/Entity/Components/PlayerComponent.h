#pragma once


#include "Engine/Entity/EntityComponent.h"
#include "Engine/Entity/StateAnnotations.h"

#include "Engine/General/View.h"
namespace KE
{
class PlayerComponent : public IEntityComponent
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
    [[=Entity::Flat{}]] glm::vec2 inputState = glm::vec2(0);
};
} // namespace KE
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
    glm::vec3 velocity = glm::vec3(0);
    [[=Entity::Flat{}]] glm::vec2 inputState = glm::vec2(0);
    bool      noclip = false;
    float timeToStep = 0.0f;
};
} // namespace KE
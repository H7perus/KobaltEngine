#pragma once


#include "Engine/Entity/Entity.h"
#include "Engine/Entity/Components/PlayerComponent.h"

namespace KE::Entity
{
class TestPlayerEntity : public Entity
{
    KE_REFLECT(TestPlayerEntity)
  public:
    PlayerComponent playerComponent;
};

} // namespace KE::Entity

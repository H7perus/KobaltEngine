#pragma once

#include "Generated/ClientEntityHeaders.h"
#include "Engine/Entity/EntityScan.h"
#include "Engine/Entity/EntityWorld.h"

namespace KE
{
template <class... Custom> void SetupClientWorld(EntityWorld& world, Custom&... custom)
{
    world.customSystems = {&custom...};
    RegisterEntitiesIn<^^KE::Entity, Custom...>(world.entityFactory);
}
}
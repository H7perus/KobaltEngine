/// TEST: This is a temporary file with a temporary API. Just so I can have it out of the way for now.
#pragma once


#include <vector>
#include "glm/glm.hpp"

#include "BasicTypeAliases.h"

struct RenderMesh;

namespace KE
{



struct TraceHit
{
    float     fraction   = 1.f; // how much of the displacement is free
    glm::vec3 normal     = glm::vec3(0.f);
    bool      startStuck = false;
};

#include "EngineDLL.h"



struct ENGINE_DLL_API TraceMesh 
{
    std::vector<glm::vec3>  positions;
    std::vector<glm::uvec3> triangles;

    // start is the centre of the box
    TraceHit TraceBox(const glm::vec3& start, const glm::vec3& displacement, const glm::vec3& halfExtents) const;
};

ENGINE_DLL_API TraceMesh BuildTraceMesh(const RenderMesh& source);

} // namespace KE
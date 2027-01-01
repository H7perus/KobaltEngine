#include "TraceScene.h"
#include "Engine/Load/RenderMesh.h"

#include <algorithm>
#include <limits>
#include <utility>

namespace KE
{
static void TraceBoxTriangle(const glm::vec3 (&v)[3], const glm::vec3& displacement, const glm::vec3& halfExtents,
                             TraceHit& hit)
{
    const glm::vec3 edges[3] = {v[1] - v[0], v[2] - v[1], v[0] - v[2]};
    const glm::vec3 box[3]   = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

    glm::vec3 axes[13] = {glm::cross(edges[0], edges[1]), box[0], box[1], box[2]};
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            axes[4 + i * 3 + j] = glm::cross(box[i], edges[j]);

    float     enter = -std::numeric_limits<float>::infinity();
    float     exit  = std::numeric_limits<float>::infinity();
    glm::vec3 normal(0.f);

    for (const glm::vec3& axis : axes)
    {
        if (glm::dot(axis, axis) < 1e-8f) // edge parallel to a box axis
            continue;

        const float a      = glm::dot(v[0], axis);
        const float b      = glm::dot(v[1], axis);
        const float c      = glm::dot(v[2], axis);
        const float radius = glm::dot(halfExtents, glm::abs(axis));
        const float low    = std::min({a, b, c}) - radius;
        const float high   = std::max({a, b, c}) + radius;
        const float speed  = glm::dot(displacement, axis);

        if (speed == 0.f)
        {
            if (low >= 0.f || high <= 0.f) // apart on this axis, forever
                return;
            continue;
        }

        float axisEnter = low / speed;
        float axisExit  = high / speed;
        if (axisEnter > axisExit)
            std::swap(axisEnter, axisExit);

        if (axisEnter > enter)
        {
            enter  = axisEnter;
            normal = speed > 0.f ? -axis : axis;
        }
        exit = std::min(exit, axisExit);
    }

    if (enter >= exit || exit <= 0.f)
        return;

    if (enter < 0.f)
    {
        hit.startStuck = true;
        return;
    }

    if (enter < hit.fraction)
    {
        hit.fraction = enter;
        hit.normal   = glm::normalize(normal);
    }
}

TraceHit TraceMesh::TraceBox(const glm::vec3& start, const glm::vec3& displacement, const glm::vec3& halfExtents) const
{
    TraceHit hit;
    for (const glm::uvec3& triangle : triangles)
    {
        const glm::vec3 v[3] = {positions[triangle.x] - start, positions[triangle.y] - start,
                                positions[triangle.z] - start};
        TraceBoxTriangle(v, displacement, halfExtents, hit);
    }
    return hit;
}

TraceMesh BuildTraceMesh(const RenderMesh& source)
{
    TraceMesh result;

    for (const RenderPrimitive& primitive : source.primitives)
    {
        if (primitive.materialName == "Material") // the movable sphere
            continue;

        const u32 first = u32(result.positions.size());
        result.positions.insert(result.positions.end(), primitive.pos.begin(), primitive.pos.end());

        for (size_t i = 0; i + 2 < primitive.indices.size(); i += 3)
            result.triangles.push_back(first + glm::uvec3(primitive.indices[i], primitive.indices[i + 1], primitive.indices[i + 2]));
    }

    return result;
}

} // namespace KE
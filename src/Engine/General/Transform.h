#pragma once


#include "glm/ext/matrix_transform.hpp"
#include "glm/gtc/quaternion.hpp"
#define GLM_ENABLE_EXPERIMENTAL
#include "glm/glm.hpp"
#include "glm/gtx/quaternion.hpp"
#include "BasicTypeAliases.h"

#include "Base/Util/Interpolator.h"

namespace KE
{
    class Transform
    {
        //TODO: Review privacy of these members
        public:
        glm::vec<3, glm::f64> position_ = {0, 0, 0};
        glm::mat3 localTransform_ = glm::identity<glm::mat3>();



        Transform() = default;
        Transform(glm::vec<3, glm::f64> position, glm::mat3 localTransform) : position_(position), localTransform_(localTransform) {}
        Transform(glm::mat4 transform)
        {
            localTransform_ = glm::mat3(transform);
            position_ = transform[3];
        }
        Transform(glm::mat<4, 4, glm::f64> transform)
        {
            localTransform_ = glm::mat3(transform);
            position_ = transform[3];
        }

        inline glm::mat3x4 GetRelativeTransform(glm::vec<3, glm::f64> center) const
        {
            auto retMat = glm::mat4x3(localTransform_);
            retMat[3] = glm::vec3(position_ - center);
            return glm::transpose(retMat);
        }

    };
}

template <>
class LinearInterp<KE::Transform>
{
    public:
    static void Interpolate(KE::Transform& out, const KE::Transform& a, const KE::Transform& b, const float t)
    {
        lerp(out.position_, a.position_, b.position_, t);

        const glm::mat3& ma = a.localTransform_;
        const glm::mat3& mb = b.localTransform_;

        const glm::vec3 scaleA(glm::length(ma[0]), glm::length(ma[1]), glm::length(ma[2]));
        const glm::vec3 scaleB(glm::length(mb[0]), glm::length(mb[1]), glm::length(mb[2]));
        const glm::quat rotA = glm::quat_cast(glm::mat3(ma[0] / scaleA.x, ma[1] / scaleA.y, ma[2] / scaleA.z));
        const glm::quat rotB = glm::quat_cast(glm::mat3(mb[0] / scaleB.x, mb[1] / scaleB.y, mb[2] / scaleB.z));
        out.localTransform_ = glm::mat3_cast(glm::slerp(rotA, rotB, t));

        glm::vec3 outScale;
        lerp(outScale, scaleA, scaleB, t);

        out.localTransform_[0] *= outScale[0];
        out.localTransform_[1] *= outScale[1];
        out.localTransform_[2] *= outScale[2];
    }
};
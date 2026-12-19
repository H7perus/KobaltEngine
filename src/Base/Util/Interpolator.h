#pragma once



template<class T>
class LinearInterp
{
    public:
    static void Interpolate(T& out, const T& a, const T& b, const float t)
    {
        out = a + (b - a) * t;
    }
};

template<class T>
void lerp(T& out, const T& a, const T& b, const float t)
{
    LinearInterp<T>::Interpolate(out, a, b, t);
}

#include <glm/glm.hpp>

template <glm::length_t L, class T, glm::qualifier Q>
struct LinearInterp<glm::vec<L, T, Q>>
{
    static void Interpolate(glm::vec<L, T, Q>& out, const glm::vec<L, T, Q>& a, const glm::vec<L, T, Q>& b, const float t)
    {
        out = glm::mix(a, b, static_cast<T>(t));
    }
};

template<class T>
class HermiteInterp
{
    public:
    static void Interpolate(T& out, const T& prev, const float prevT, const T& a, const T& b, const float t)
    {
        const float t2 = t * t;
        const float t3 = t2 * t;

        const float h10 = t3 - 2.f * t2 + t;
        const float h01 = 3.f * t2 - 2.f * t3;
        const float h11 = t3 - t2;

        const float wPrev = -h10 / -prevT; // never positive
        const float wB    = h01 + h11;

        T y;
        LinearInterp<T>::Interpolate(y, a, b, wB / (1.f - wPrev)); // 1 - wPrev >= 1
        LinearInterp<T>::Interpolate(out, y, prev, wPrev);         // extrapolates away from prev
    }
};
#pragma once
#include <array>
#include <meta>


template<std::size_t N>
consteval std::array<std::size_t, N> Indices()
{
    std::array<std::size_t, N> indices{};
    for (std::size_t i = 0; i < N; ++i)
        indices[i] = i;
    return indices;
}
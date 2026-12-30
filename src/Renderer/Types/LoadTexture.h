#pragma once
#include "GpuInterface/Types/Texture.h"

namespace KE::R
{
static VK::Texture Upload(int width, int height, vk::Format format, const void* pixels);
VK::Texture LoadTexture(const std::string& path);

}
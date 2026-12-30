///TODO: SUPER TEMPORARY HACK

#include "LoadTexture.h"

#include "glm/gtc/packing.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "stb_image.h"
#include "tinyexr.h"

#include <stdexcept>
#include <vector>

namespace KE::R
{
static VK::Texture Upload(int width, int height, vk::Format format, const void* pixels)
{
    VK::Texture texture(0, width, height, format, vk::ImageUsageFlagBits::eSampled,
                        vk::MemoryPropertyFlagBits::eDeviceLocal, true);
    texture.UploadPixels(pixels);
    return texture;
}

VK::Texture LoadTexture(const std::string& path)
{
    int width, height;

    if (path.ends_with(".exr"))
    {
        float*      pixels = nullptr;
        const char* error  = nullptr;
        if (LoadEXR(&pixels, &width, &height, path.c_str(), &error) != TINYEXR_SUCCESS)
            throw std::runtime_error("Could not load " + path + ": " + (error ? error : ""));

        std::vector<u64> half(size_t(width) * height);
        for (size_t i = 0; i < half.size(); i++)
            half[i] = glm::packHalf4x16(glm::make_vec4(pixels + i * 4));
        free(pixels);

        return Upload(width, height, vk::Format::eR16G16B16A16Sfloat, half.data());
    }

    int      channels;
    stbi_uc* pixels = stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (!pixels)
        throw std::runtime_error("Could not load " + path);

    VK::Texture texture = Upload(width, height, vk::Format::eR8G8B8A8Srgb, pixels);
    stbi_image_free(pixels);
    return texture;
}
} // namespace KE::R
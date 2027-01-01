#include "RenderContext.h"
#include "GpuInterface/Types/ResourceSet.h"

#include "Renderer/Types/FrameData.h"
#include "Types/Texture.h"
#include "vulkan/vulkan.hpp"

KE::R::RenderContext::RenderContext()
{
    vertexPosBuffer = VK::Buffer(0, 1000000, vk::BufferUsageFlagBits::eVertexBuffer,
                                 vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);

    HDRFramebuffer =
        VK::ResourceSet<VK::Texture>({}, 0, 1600, 900,vk::Format::eR16G16B16A16Sfloat,
                                     vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eSampled,
                                     vk::MemoryPropertyFlagBits::eDeviceLocal, true);
    
    depthBuffer = VK::Texture(0, 1600, 900,vk::Format::eD32Sfloat, vk::ImageUsageFlagBits::eDepthStencilAttachment, vk::MemoryPropertyFlagBits::eDeviceLocal, false);
    

    transformBuffers = VK::ResourceSet<VK::Buffer>(
        {VK::FRAMEALIGNED, numFramesInFlight}, 0, sizeof(glm::mat3x4) * 100, vk::BufferUsageFlagBits::eStorageBuffer,
        vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent, true);

    FrameDataBuffers = VK::ResourceSet<VK::Buffer>(
        {VK::FRAMEALIGNED, numFramesInFlight}, 0, sizeof(FrameData_t), vk::BufferUsageFlagBits::eUniformBuffer,
        vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent, true);
}


KE::R::RenderContext& KE::R::RenderContext::GetInstance()
{
    static RenderContext instance;
    return instance;
}
std::shared_ptr<KE::R::Mesh> KE::R::RenderContext::AddMesh(RenderMesh loadedMesh, std::string meshName)
{
    std::shared_ptr<Mesh> mesh = std::make_shared<Mesh>();

    mesh->submeshes_.resize(loadedMesh.primitives.size());

    int primIndex = -1;
    for (auto& primitive : loadedMesh.primitives)
    {
        primIndex++;

        auto& submesh = mesh->submeshes_[primIndex];
        submesh.attributeDescs_.resize(3);
        submesh.attributeDescs_[0].binding = 0;
        submesh.attributeDescs_[0].format  = vk::Format::eR32G32B32Sfloat;
        submesh.attributeDescs_[0].offset  = 0;
        submesh.firstVertex_               = AddVerticesToPosBuffer(primitive.pos);
        // test Normals:
        submesh.attributeDescs_[1].location = 1;
        submesh.attributeDescs_[1].binding  = 1;
        submesh.attributeDescs_[1].format   = vk::Format::eR32G32B32Sfloat;
        submesh.attributeDescs_[1].offset   = 0;
        // test UVs:
        submesh.attributeDescs_[2].location = 2;
        submesh.attributeDescs_[2].binding  = 1;
        submesh.attributeDescs_[2].format   = vk::Format::eR32G32Sfloat;
        submesh.attributeDescs_[2].offset   = 12;

        submesh.stride_ = 0;
        for (const auto& [name, offset, size] : primitive.attributes)
            submesh.stride_ += size * 4;

        size_t attribBytes = primitive.attrib.size() * 4;
        submesh.vertexAttributes_ =
            VK::Buffer(0, attribBytes, vk::BufferUsageFlagBits::eVertexBuffer,
                       vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
        memcpy(submesh.vertexAttributes_.map(), primitive.attrib.data(), attribBytes);
        submesh.vertexAttributes_.unmap();

        submesh.indices_ =
            VK::Buffer(0, 4 * primitive.indices.size(), vk::BufferUsageFlagBits::eIndexBuffer,
                       vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
        u32* indexBufferPointer = (u32*)submesh.indices_.map();
        memcpy(indexBufferPointer, primitive.indices.data(), primitive.indices.size() * 4);
        submesh.indices_.unmap();

        submesh.count_ = primitive.indices.size();

        if (primitive.materialName == "orangebox" || primitive.materialName == "greybox")
        {
            VK::Texture& grid = primitive.materialName == "orangebox" ? orangeGrid : greyGrid;
            submesh.pipeline_ = 1;
            submesh.textures_ = {VK::DescriptorHandle(grid, sampler), VK::DescriptorHandle(lightmap, sampler)};
        }
    }

    meshes_.try_emplace(meshName, mesh);

    return mesh;
};

u32 KE::R::RenderContext::AddVerticesToPosBuffer(std::vector<glm::vec3> vertices)
{
    glm::vec3* vertexBuffPointer = (glm::vec3*)vertexPosBuffer.map() + currentVertexOffset;

    memcpy(vertexBuffPointer, vertices.data(), vertices.size() * 3 * 4);

    u32 returnOffset = currentVertexOffset;
    currentVertexOffset += vertices.size();
    return returnOffset;
};
#pragma once
#include "RenderTriangle.h"

#include "Engine/General/View.h"
#include "GpuInterface/ShaderCompile/SlangCompileContext.h"

#include "GpuInterface/Types/DeviceManager.h"

#include "Base/Time/Clocks.h"
#include "Engine/General/Perspective.h"
#include "GpuInterface/Types/PipelineGraphics.h"
#include "Renderer/Types/RenderContext.h"
#include "ShaderCompile/ShaderReflection.h"
#include "Types/DescriptorHandle.h"
#include "glm/ext/quaternion_geometric.hpp"
#include "vulkan/vulkan.hpp"


#include <glm/ext/matrix_transform.hpp>
#include <vulkan/vulkan_core.h>


f32 vertexAttribs[] = {1.0, 0.0, 0.0, 0.5, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 1.0, 1.0};


KE::VK::RenderTriangle::RenderTriangle()
{
    Writes("SwapchainOutput");
    Writes("HDRFramebuffer");

    stageFlags_ = vk::PipelineStageFlagBits2::eVertexShader | vk::PipelineStageFlagBits2::eFragmentShader |
                  vk::PipelineStageFlagBits2::eColorAttachmentOutput;

    f32 vertexPos[] = {0.0f, 0.0f, 1.0f, 1.0f, 0.0f, -1.0f, -1.0f, 0.0f, -1.0f};

    f32* mappedPosBuffer = (float*)KE::R::RenderContext::GetInstance().vertexPosBuffer.map();
    memcpy(mappedPosBuffer, vertexPos, sizeof(vertexPos));
    KE::R::RenderContext::GetInstance().vertexPosBuffer.unmap();


    KE::VK::SlangCompileContext compileContext;
    SlangCompiledUnit           slangGraphicsShader =
        compileContext.CompileShaderPath("../../../../../Engine/src/Renderer/Shaders/ErrorModel.slang");


    std::vector<CompileTimeConstantValue> specConstValues;

    specConstValues.push_back({.name = "isRed", .value = 2});


    auto specialised = slangGraphicsShader.Specialise(compileContext.session, specConstValues);

    auto targetCode = slangGraphicsShader.getTargetCode();

    int testSize = targetCode->getBufferSize();

    auto& pipelines = R::RenderContext::GetInstance().pipelines;
    pipelines.push_back(std::make_shared<PipelineGraphics>(0, specialised, true, vk::Format::eR16G16B16A16Sfloat));

    SlangCompileContext levelContext;
    SlangCompiledUnit   levelShader =
        levelContext.CompileShaderPath("../../../../../Engine/src/Renderer/Shaders/TestLevel.slang");
    auto levelSpecialised = levelShader.Specialise();
    pipelines.push_back(std::make_shared<PipelineGraphics>(0, levelSpecialised, true, vk::Format::eR16G16B16A16Sfloat));
};


KE::VK::RenderTriangle::RenderTriangle(u32 swapchainIndex, VkGpuInterface* gpuInterface)
    : swapchainIndex_(swapchainIndex), gpuInterface_(gpuInterface)
{
    Writes("SwapchainOutput");
    Writes("HDRFramebuffer");

    stageFlags_ = vk::PipelineStageFlagBits2::eVertexShader | vk::PipelineStageFlagBits2::eFragmentShader |
                  vk::PipelineStageFlagBits2::eColorAttachmentOutput;

    f32 vertexPos[] = {0.0f, 1.0f, 0.0f, -1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f};

    f32* mappedPosBuffer = (float*)KE::R::RenderContext::GetInstance().vertexPosBuffer.map();
    memcpy(mappedPosBuffer, vertexPos, sizeof(vertexPos));
    KE::R::RenderContext::GetInstance().vertexPosBuffer.unmap();
}

void KE::VK::RenderTriangle::Execute(vk::CommandBuffer cmd)
{

    auto& renderContext = R::RenderContext::GetInstance();

    mesh = &renderContext.meshes_["../../../../../assets/testscenes/greyboxYup.gltf"]->submeshes_[0];

    SwapchainOutput& swapchainOutput = writes_["SwapchainOutput"].GetResourceRef<SwapchainOutput>();

    Texture& HDRFramebuffer = writes_["HDRFramebuffer"].GetResourceRef<Texture>();


    VK::Buffer& posBuffer = KE::R::RenderContext::GetInstance().vertexPosBuffer;

    vk::ImageMemoryBarrier2 barrier{};
    barrier.srcStageMask  = vk::PipelineStageFlagBits2::eNone;
    barrier.srcAccessMask = vk::AccessFlagBits2::eNone;
    barrier.dstStageMask  = vk::PipelineStageFlagBits2::eColorAttachmentOutput;
    barrier.dstAccessMask = vk::AccessFlagBits2::eColorAttachmentWrite;

    barrier.oldLayout        = vk::ImageLayout::eGeneral;
    barrier.newLayout        = vk::ImageLayout::eColorAttachmentOptimal;
    barrier.image            = HDRFramebuffer.GetVkImage();
    barrier.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};

    vk::DependencyInfo depInfo{};
    depInfo.imageMemoryBarrierCount = 1;
    depInfo.pImageMemoryBarriers    = &barrier;

    cmd.pipelineBarrier2(depInfo);

    vk::RenderingAttachmentInfo colorAttachment{};
    colorAttachment.imageView   = HDRFramebuffer.GetVkImageView();
    colorAttachment.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
    colorAttachment.loadOp      = vk::AttachmentLoadOp::eClear;
    colorAttachment.storeOp     = vk::AttachmentStoreOp::eStore;
    colorAttachment.clearValue  = vk::ClearColorValue{0.1f, 0.1f, 0.1f, 1.0f};

    vk::RenderingInfo renderingInfo{};
    renderingInfo.renderArea           = vk::Rect2D{{0, 0}, swapchainOutput.GetExtent()};
    renderingInfo.layerCount           = 1;
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachments    = &colorAttachment;

    vk::ImageMemoryBarrier2 depthBarrier{};
    depthBarrier.srcStageMask  = vk::PipelineStageFlagBits2::eLateFragmentTests;
    depthBarrier.srcAccessMask = vk::AccessFlagBits2::eDepthStencilAttachmentWrite;
    depthBarrier.dstStageMask =
        vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests;
    depthBarrier.dstAccessMask =
        vk::AccessFlagBits2::eDepthStencilAttachmentRead | vk::AccessFlagBits2::eDepthStencilAttachmentWrite;
    depthBarrier.oldLayout        = vk::ImageLayout::eUndefined; // cleared every frame
    depthBarrier.newLayout        = vk::ImageLayout::eDepthAttachmentOptimal;
    depthBarrier.image            = renderContext.depthBuffer.GetVkImage();
    depthBarrier.subresourceRange = {vk::ImageAspectFlagBits::eDepth, 0, 1, 0, 1};
    cmd.pipelineBarrier2(vk::DependencyInfo{}.setImageMemoryBarriers(depthBarrier));

    vk::RenderingAttachmentInfo depthAttachment{};
    depthAttachment.imageView      = renderContext.depthBuffer.GetVkImageView();
    depthAttachment.imageLayout    = vk::ImageLayout::eDepthAttachmentOptimal;
    depthAttachment.loadOp         = vk::AttachmentLoadOp::eClear;
    depthAttachment.storeOp        = vk::AttachmentStoreOp::eDontCare;
    depthAttachment.clearValue     = vk::ClearDepthStencilValue{0.0f, 0}; // far = 0
    renderingInfo.pDepthAttachment = &depthAttachment;

    cmd.beginRendering(renderingInfo);

    vk::Viewport viewport{};
    viewport.x        = 0.0f;
    viewport.y        = 0.0f;
    viewport.width    = swapchainOutput.GetExtent().width;
    viewport.height   = swapchainOutput.GetExtent().height;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    cmd.setViewport(0, viewport);

    vk::Rect2D scissor{{0, 0}, swapchainOutput.GetExtent()};
    cmd.setScissor(0, scissor);

    cmd.bindResourceHeapEXT(ContextManager::GetDevice(0).GetResourceHeapBindInfoPtr());
    cmd.bindSamplerHeapEXT(ContextManager::GetDevice(0).GetSamplerHeapBindInfoPtr());

    std::array<vk::VertexInputBindingDescription2EXT, 2> bindings;
    bindings[0].binding = 0;
    bindings[0].stride  = 12;
    bindings[0].divisor = 1;
    bindings[1].binding = 1;
    bindings[1].divisor = 1;

    for (auto& [store, component] : renderContext.staticOpaqueRenderables)
    {
        vk::HostAddressRangeConstEXT range;
        range.address = &component->gpuTransformIndex;
        range.size    = sizeof(component->gpuTransformIndex);

        vk::PushDataInfoEXT pushInfo;
        pushInfo.offset = sizeof(DescriptorHandle);
        pushInfo.data   = range;
        cmd.pushDataEXT(pushInfo);

        for (auto& submesh : component->mesh->submeshes_)
        {
            std::array<vk::Buffer, 2>     buffers = {posBuffer.GetVkBuffer(), submesh.vertexAttributes_.GetVkBuffer()};
            std::array<vk::DeviceSize, 2> offsets = {submesh.firstVertex_ * sizeof(glm::vec3), 0};

            bindings[1].stride = submesh.stride_;
            cmd.setVertexInputEXT(bindings, submesh.attributeDescs_);
            cmd.bindVertexBuffers(0, 2, buffers.data(), offsets.data());
            cmd.bindIndexBuffer(submesh.indices_.GetVkBuffer(), 0, vk::IndexType::eUint32);

            cmd.bindPipeline(vk::PipelineBindPoint::eGraphics,
                             renderContext.pipelines[submesh.pipeline_]->GetPipeline());

            vk::PushDataInfoEXT texturePush;
            texturePush.offset       = 16;
            texturePush.data.address = submesh.textures_.data();
            texturePush.data.size    = sizeof(submesh.textures_);
            cmd.pushDataEXT(texturePush);
            cmd.drawIndexed(submesh.count_, 1, 0, 0, 0);
        }
    }

    cmd.endRendering();

    vk::ImageMemoryBarrier2 toSampled{};
    toSampled.srcStageMask     = vk::PipelineStageFlagBits2::eColorAttachmentOutput;
    toSampled.srcAccessMask    = vk::AccessFlagBits2::eColorAttachmentWrite;
    toSampled.dstStageMask     = vk::PipelineStageFlagBits2::eFragmentShader;
    toSampled.dstAccessMask    = vk::AccessFlagBits2::eShaderRead;
    toSampled.oldLayout        = vk::ImageLayout::eColorAttachmentOptimal;
    toSampled.newLayout        = vk::ImageLayout::eGeneral;
    toSampled.image            = HDRFramebuffer.GetVkImage();
    toSampled.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};

    vk::DependencyInfo depInfo2{};
    depInfo2.imageMemoryBarrierCount = 1;
    depInfo2.pImageMemoryBarriers    = &toSampled;

    cmd.pipelineBarrier2(depInfo2);
}

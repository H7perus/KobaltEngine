#pragma once

#include "Engine/General/View.h"
#include "GpuInterface/Types/TaskNode.h"

#include "GpuInterface/Types/PipelineGraphics.h"

#include "vulkan/vulkan.hpp"

#include "RendererDLL.h"

namespace KE::R
{
class RENDERER_DLL_API UpdateBuffers : public VK::ITaskNode
{
  public:
    KE::View* view;
    UpdateBuffers(KE::View* view) : view(view) {};
    ~UpdateBuffers() = default;


    virtual void Execute(vk::CommandBuffer cmd) override;
};

} // namespace KE::R
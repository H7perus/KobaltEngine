#pragma once
#include "Engine/Entity/EntityStore.h"
#define VULKAN_HPP_DISPATCH_LOADER_DYNAMIC 1
#include "GpuInterface/Types/TaskGraph.h"
#include "GpuInterface/Types/Texture.h"

#include "Renderer/Types/EntityComponents/StaticMeshComponent.h"
#include "Engine/Interfaces/IRenderer.h"

#include "SDL3/SDL.h"
#include "RendererDLL.h"

namespace KE::R
{
class RENDERER_DLL_API 
[[=FrameSchedule::Custom]]  
Renderer : public IRenderer
{
    KE_REFLECT(Renderer)
    VK::TaskGraph taskGraph_;

    KE::VK::Texture testTexture;
  public:
    Renderer();
    ~Renderer() = default;
    
    Renderer(const Renderer&)            = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer(Renderer&&)                 = default;
    Renderer& operator=(Renderer&&)      = default;

    // TEMP:
    KE::View view;

    void AddEntity(Entity::EntityStoreBase& entity, StaticMeshComponent& comp);

    //virtual void UnregisterComponent(Entity::Entity& entity, StaticMeshComponent& comp);


    virtual void Init(SDL_Window*& windowPtr) override;

    void UpdateView(KE::View& view) {this->view = view;}

    virtual void Draw() override;
};
} // namespace KE
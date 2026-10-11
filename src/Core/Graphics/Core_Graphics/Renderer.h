#pragma once
#include "Core_ECS/RegistryView.h"
#include "Core_Graphics/Camera.h"

// Gonna render entities based on the IRendererView, and the associated 
// Position/Color Components (or whatever other components go with 
// the uniform data struct) and the Mesh/Material Components

namespace Core{
   class Renderer{
      public:
         using RendererView = RegistryView<TransformComponent, MeshComponent, MaterialComponent>;

         Renderer(RenderDevice* device, AssetManager& assetManager);

         void renderEntities(RendererView& view, Camera& camera);

      private: 
         RenderDevice* m_device;
         AssetManager& m_assetManager;
   };

} // namespace Core

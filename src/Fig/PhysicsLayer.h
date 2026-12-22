#pragma once
#include "Core_ECS/Components.h"
#include "Core_ECS/SortedRegistry.h"
#include "Core_UI/Gui.h"
#include "Layer.h"
#include "Core_Graphics/Camera.h"
#include "Core_Graphics/Renderer.h"

namespace Core{
   class AssetManager;
   class RenderDevice;
} // namespace Core

class PhysicsLayer : public Core::Layer {
   public:
      PhysicsLayer();
      PhysicsLayer(Core::RenderDevice* renderDevice, Core::AssetManager& assetManager);

      void onUpdate(float dt) override;
      void onRender() override;
   private:
      void renderUI();
      void entityUI(Core::EntityID entity, Core::Gui::Widgets& w);

      using Pack = Core::ComponentPack<
         Core::TransformComponent,
         Core::MeshComponent,
         Core::MaterialComponent,
         Core::RigidBodyComponent,
         Core::ColliderComponent>;

      using Registry = Core::SortedRegistry<Core::tempComperand, Core::tempCompare, Pack>;

      Registry m_registry;
      Core::Gui m_gui;
      Core::AssetManager& m_assetManager;
      Core::Renderer m_renderer;
      Core::Camera m_camera;
      Core::EntityID m_dynamicEntity {};
      Core::EntityID m_staticEntity {};
};

#include "PhysicsLayer.h"
#include "Application.h"
#include "Core_ECS/Components.h"
#include "Core_UI/Gui.h"
#include "Physics/Core_Physics/PhysicsWorld.h"

PhysicsLayer::PhysicsLayer(Core::RenderDevice* renderDevice, Core::AssetManager& assetManager)
   : m_registry { 2 }
   , m_gui {}
   , m_assetManager { assetManager }
   , m_renderer { renderDevice, assetManager }
   , m_camera {{0, 0, 20}, 45.f, 
            static_cast<float>(m_window->getWidth()),
            static_cast<float>(m_window->getHeight()),
            {0,0,0}}
{
   Core::MeshHandle h_mesh = m_assetManager.loadMesh("Resources/Meshes/cube2.obj");
   Core::MaterialHandle h_mat = m_assetManager.loadMaterial("Resources/Materials/Color.fmat");
   m_currEntity = m_registry.registerNewEntity(Core::tempComperand(),
         Core::TransformComponent {},
         Core::MeshComponent {h_mesh},
         Core::MaterialComponent {h_mat},
         Core::RigidBodyComponent {}, 
         Core::ColliderComponent {} );
   Core::EntityID floor = m_registry.registerNewEntity(Core::tempComperand(),
         Core::TransformComponent {},
         Core::MeshComponent {h_mesh},
         Core::MaterialComponent {m_assetManager.duplicateMaterial(h_mat)},
         Core::ColliderComponent {} );

   auto& transform = m_registry.getComponent<Core::TransformComponent>(floor);
   transform.val.position[1] = -6;
   transform.val.scale = {7, 0.02, 5};
}

PhysicsLayer::PhysicsLayer()
   : PhysicsLayer { Core::Application::get().getRenderDevice(), Core::Application::get().getAssetManager()}
{ }

void PhysicsLayer::onUpdate(float dt) {
   Core::PhysicsWorld world { };
   world.step(m_registry, dt);
}

void PhysicsLayer::onRender() {
   m_renderer.renderEntities(m_registry, m_camera);

   renderUI();
}

void PhysicsLayer::renderUI(){
   static bool open = true;
   m_gui.beginFrame();
   if(open){
      const int WIDTH { 200 };
      const int HEIGHT { 400 };
      const int WINDOW_WIDTH {m_window->getWidth()};
      Core::Gui::Window window { &m_gui, "Scene", open, {WIDTH, HEIGHT}, 
         {WINDOW_WIDTH - WIDTH, 0}};

      // TODO: Should I add a way to have the component draw itself? Maybe not. 
      // TODO: What about the material? That is decently confusing and could 
      // benefit from that

      if(auto transformGroup = window.group("Transform Settings", true)){
         Core::TransformComponent transform = m_registry.getComponent<Core::TransformComponent>(m_currEntity);
         bool changed = false;

         if(auto positionGroup = transformGroup.group("Position", true)){
            if(positionGroup.slider({"x", "y", "z"}, transform.val.position))
               changed = true;
         }

         if(auto rotationGroup = transformGroup.group("Rotation")){
            if(rotationGroup.slider({"x", "y", "z"}, transform.val.rotation_ccw))
               changed = true;
         }

         if(auto scaleGroup = transformGroup.group("scale")){
            if(scaleGroup.slider({"x", "y", "z"}, transform.val.scale))
               changed = true;
         }

         if(changed)
            m_registry.updateComponent(m_currEntity, std::move(transform));
      }
   
      if(auto materialGroup = window.group("Material Settings")){
         Core::Material& mat = m_assetManager.getMaterial(m_registry.getComponent<Core::MaterialComponent>(m_currEntity));
         const auto& metadata = mat.getUniformMetadata();
         for(const Core::Material::UniformMetadata& uniform : metadata){
            bool changed { false };
            Core::ShaderData var = mat.getVariable(uniform.name);
            void* ptr = std::visit(Core::ShaderVisitors::GetVoidPtr {var}, var);

            std::byte* base = static_cast<std::byte*>(ptr);
            std::size_t offset { 0 };

            for(std::size_t i { 0 }; i < uniform.widgets.size(); ++i){
               if(uniform.widgets[i]->draw(materialGroup, uniform.labels[i], base + offset, i))
                  changed = true;

               offset += static_cast<std::size_t>(uniform.widgets[i]->primitiveCount()) * uniform.widgets[i]->primitiveSize();
            }

            if(changed){
               mat.setVariable(uniform.name, var);
            }
         }
      }

      if(window.button("Reset")){
         Core::TransformComponent& transform = m_registry.getComponent<Core::TransformComponent>(m_currEntity);
         Core::RigidBodyComponent& rigidBody = m_registry.getComponent<Core::RigidBodyComponent>(m_currEntity);

         transform.val.position = { 0, 0, 0 };
         rigidBody.val = { 0, 0, 0 };
      }
   }

   m_gui.render();
}

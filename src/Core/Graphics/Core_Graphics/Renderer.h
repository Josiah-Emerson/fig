#pragma once
#include "Core_ECS/RegistryView.h"
#include "Core_Graphics/Camera.h"
#include "Core_Graphics/RenderPass.h"

namespace Core{
   class Renderer{
      public:
         using RendererView = RegistryView<TransformComponent, MeshComponent, MaterialComponent>;

         Renderer(RenderDevice* device, AssetManager& assetManager);

         template <typename U, typename C, typename... T>
         // TODO: For better error messaging can add a:
         // requires (Concepts::is_in_pack) for all the types I want
         void renderEntities(SortedRegistry<U, C, ComponentPack<T...>>& reg, Camera& camera);

      private: 
         RenderDevice* m_device;
         AssetManager& m_assetManager;
   };

   // TODO:: refactor (specifically with like our use of RendererView), and how 
   // can we make it more agnostic
   template<typename U, typename C, typename... T>
   void Renderer::renderEntities(SortedRegistry<U, C, ComponentPack<T...>>& reg, Camera& camera){
      Linear::fmat4 M {};
      Linear::fmat4 V = camera.viewMatrix();
      Linear::fmat4 P = camera.projectionMatrix();
      Linear::fmat4 MVP {};
      Linear::fmat4 MVP_T {};

      RenderPassDesc pass { };

      CommandList* cmd = m_device->beginCommandList();
      cmd->beginRenderPass(pass);

      for(const auto& [id, tran, h_mesh, h_mat] : RendererView { reg }){
         M = Linear::modelMatrix(tran.val.position, tran.val.rotation_ccw, tran.val.scale);
         MVP = P * V * M;
         MVP_T = MVP.transpose();

         UniformCameraData data{
            .MVP = MVP_T,
         };

         const Material& material = m_assetManager.getMaterial(h_mat);
         const Mesh& mesh = m_assetManager.getMesh(h_mesh);

         cmd->bindShaderPipeline(material.getShaderPipelineHandle());
         cmd->bindVertexBuffer(mesh.vBuf);
         cmd->bindIndexBuffer(mesh.eBuf);
         cmd->setUniformBufferData(StandardUniformBlock::FIG_CAMERA_DATA, &data);

         // bind any custom values
         const std::vector<Material::UniformMetadata>& uniforms = material.getUniformMetadata();
         for(const Material::UniformMetadata& uniform : uniforms){
            cmd->setUniformVariable(uniform.name, material.getVariable(uniform.name));
         }

         cmd->drawElement(mesh.elementCnt);
      }
      cmd->endRenderPass();

      RenderPassDesc colliderPass { 
         .colorLoadOp   = LoadOp::KEEP,
         .colorStoreOp  = StoreOp::NO_STORE,
         .depthLoadOp   = LoadOp::KEEP,
         .depthStoreOp  = StoreOp::NO_STORE,
         .drawPrim      = DrawPrimitive::LINE,
      };
      cmd->beginRenderPass(colliderPass);

      for(const auto& [id, tran, coll] : RegistryView<TransformComponent, ColliderComponent> { reg }){
         M = Linear::modelMatrix(tran.val.position, tran.val.rotation_ccw, tran.val.scale);
         MVP = P * V * M;
         MVP_T = MVP.transpose();

         UniformCameraData data{
            .MVP = MVP_T,
         };

         const Material& material = m_assetManager.getMaterial(coll.val.materialHandle);
         const Mesh& mesh = m_assetManager.getMesh(coll.val.meshHandle);

         cmd->bindShaderPipeline(material.getShaderPipelineHandle());
         cmd->bindVertexBuffer(mesh.vBuf);
         cmd->bindIndexBuffer(mesh.eBuf);
         cmd->setUniformBufferData(StandardUniformBlock::FIG_CAMERA_DATA, &data);

         // bind any custom values
         const std::vector<Material::UniformMetadata>& uniforms = material.getUniformMetadata();
         for(const Material::UniformMetadata& uniform : uniforms){
            cmd->setUniformVariable(uniform.name, material.getVariable(uniform.name));
         }

         cmd->drawElement(mesh.elementCnt);
      }
      cmd->endRenderPass();

      m_device->submitCommandList(cmd);
   }

} // namespace Core

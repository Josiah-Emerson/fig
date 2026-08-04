#pragma once
#include "Renderer.h"
#include "Core_Utils/Linear/Vector.h"
#include "RenderPass.h"
#include "Core_Graphics/CommandList.h"
#include "Core_Graphics/RenderDevice.h"
#include "Core_Graphics/ShaderPipeline.h"
#include "Core_Graphics/Mesh.h"
#include "Core_Graphics/Material.h"
#include "Core_Utils/Linear/Matrix.h"
#include "Core_Utils/Linear/MatrixTransform.h"
#include "Core_Utils/Log.h"

namespace Core{

   Renderer::Renderer(RenderDevice* device, AssetManager& assetManager)
      : m_device(device)
      , m_assetManager { assetManager }
   { 
      FIG_ASSERT(m_device, "nullptr to render device");
   }

   /*
   void Renderer::renderEntities(RendererView& view, Camera& camera){
      auto& positions = view->positionPool();
      auto& meshes = view->meshPool();
      auto& materials = view->materialPool();
      std::size_t entityCount = positions.size();

      Linear::fmat4 M {};
      Linear::fmat4 V = camera.viewMatrix();
      Linear::fmat4 P = camera.projectionMatrix();
      Linear::fmat4 MVP {};
      Linear::fmat4 MVP_T {};

      RenderPassDesc pass { };

      CommandList* cmd = m_device->beginCommandList();
      cmd->beginRenderPass(pass);

      // TODO: Assert/check on sizes
      for(std::size_t i { 0 }; i < entityCount; ++i){
         PositionComponent position = positions[i];
         MeshHandle h_mesh = meshes[i];
         MaterialHandle h_material = materials[i];

         M = Linear::modelMatrix(position.val, Linear::fvec3{1, 1, 1}, Linear::fvec3{1, 1, 1});
         MVP = P * V * M;
         MVP_T = MVP.transpose();

         UniformCameraData data { 
            .MVP = MVP_T,
         };

         const Material& material = m_assetManager.getMaterial(h_material);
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
      m_device->submitCommandList(cmd);
   }
   */

   void Renderer::renderEntities(RendererView& view, Camera& camera){
      Linear::fmat4 M {};
      Linear::fmat4 V = camera.viewMatrix();
      Linear::fmat4 P = camera.projectionMatrix();
      Linear::fmat4 MVP {};
      Linear::fmat4 MVP_T {};

      RenderPassDesc pass { };

      CommandList* cmd = m_device->beginCommandList();
      cmd->beginRenderPass(pass);

      for(const auto& [pos, h_mesh, h_mat] : view){
         M = Linear::modelMatrix(pos.val, Linear::fvec3{1, 1, 1}, Linear::fvec3{1, 1, 1});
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
      m_device->submitCommandList(cmd);
   }

} // namespace Core

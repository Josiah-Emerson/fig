#pragma once
#include <filesystem>
#include "AssetHandles.h"
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
#include "Core_AssetManager/InternalReader.h"
#include "Core_Utils/Log.h"
#include "FMATReader.h"
#include "Core_Graphics/Mesh.h"
#include "Core_Graphics/Material.h"

namespace Core{
   class RenderDevice;

   class AssetManager{
      public: 
         AssetManager(RenderDevice* rd);

         // if internal, looks in the internal folder, otherwise a specific folder path
         MeshHandle loadMesh(const std::string& path, bool internal = false);
         MeshHandle loadMesh(const char* path, bool internal = false);
         // TODO: How to handle making duplicates of this?
         // returns the mesh handle associated with 
         MeshHandle loadMeshFromInternalName(const std::string& name);
         MeshHandle loadMeshFromInternalName(const char* name);

         MaterialHandle loadMaterial(const std::string& path, bool internal = false);
         MaterialHandle loadMaterial(const char* path, bool internal = false);
         MaterialHandle loadMaterialFromInternalName(const std::string& name);
         MaterialHandle loadMaterialFromInternalName(const char* path);
         // Returns a handle to a separate material with the same render pipeline
         MaterialHandle duplicateMaterial(MaterialHandle hMat);

         const Mesh& getMesh(MeshHandle hMesh) const;
         Mesh& getMesh(MeshHandle hMesh);
         const Material& getMaterial(MaterialHandle hMaterial) const;
         Material& getMaterial(MaterialHandle hMaterial);

      private: 
         struct ShaderPipelineKey{
            std::string vertexPath;
            std::string fragmentPath;

            bool operator==(const ShaderPipelineKey& other) const;
         };

         struct ShaderPipelineKeyHash{
            std::size_t operator()(const ShaderPipelineKey& key) const noexcept;
         };

         ShaderPipelineHandle getOrCreateShaderPipeline(const FMATReader::FMATObject& fmatObject);

         ShaderData getDefaultData(const ShaderTypeDescription& typeDesc);

         template<ShaderVisitors::IsPrimitiveType T>
         ShaderData getDefaultDataTyped(std::size_t pCnt, T def);

         std::vector<std::shared_ptr<const IUniformWidget>> getDefaultWidgets(const ShaderTypeDescription& typeDesc);

         bool loadInternals();
         // NOTE: This only validates that the file exists, the name is not a duplicate,
         // and that if the file does exist, it's extension is supported and matches the 
         // expected types for the AssetCategory
         bool validateInternalAssetObject(const InternalReader::InternalAssetObject& obj);
         AssetHandle createAsset(const InternalReader::InternalAssetObject& obj);

      private: 
         RenderDevice* m_device;

         // Asset Storage
         std::vector<Mesh> m_meshes;
         std::vector<Material> m_materials;

         // Asset cache
         std::unordered_map<std::filesystem::path, MeshHandle>                               m_meshCache;
         std::unordered_map<std::filesystem::path, MaterialHandle>                           m_materialCache;
         std::unordered_map<ShaderPipelineKey, ShaderPipelineHandle, ShaderPipelineKeyHash>  m_shaderPipelineCache;
         // std::set so that the internal assets can be ordered to be iterated through in categories easily
         std::set<InternalAsset, std::less<>>                                                m_internalAssetsCache;
   };

   template<ShaderVisitors::IsPrimitiveType T>
   ShaderData AssetManager::getDefaultDataTyped(std::size_t pCnt, T def){
      ShaderData ret;
      switch(pCnt){
         case(1): 
            ret = def;
            break;
         case(2): 
            ret = Linear::Vector<T, 2> (def);
            break;
         case(3): 
            ret = Linear::Vector<T, 3> (def);
            break;
         case(4): 
            ret = Linear::Vector<T, 4> (def);
            break;
         case(9): 
            ret = Linear::Matrix<T, 3, 3> (def);
            break;
         case(16): 
            ret = Linear::Matrix<T, 4, 4> (def);
            break;
         default: 
            FIG_UNREACHABLE("Invalid or unhandled primitive count")
      }

      return std::move(ret);
   }

   template<>
   ShaderData AssetManager::getDefaultDataTyped<bool>(std::size_t pCnt, bool def);
} // namespace Core

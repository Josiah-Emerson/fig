#include "AssetManager.h"
#include "Core_AssetManager/InternalAssets.h"
#include "Core_AssetManager/InternalReader.h"
#include "Core_AssetManager/UVarDescriptionLoader.h"
#include "Core_Graphics/Material.h"
#include "Core_Graphics/ShaderData.h"
#include "Core_Graphics/ShaderPipeline.h"
#include "Core_Utils/Log.h"
#include "MeshLoader.h"
#include "Core_UI/UniformVariableWidgetRegistry.h"
#include <filesystem>
#include <string>

namespace Core{
   AssetManager::AssetManager(RenderDevice* rd)
      : m_device(rd)
   {
      FIG_ASSERT(m_device, "Error during AssetManager start up: Invalid render device");
      bool internals = loadInternals();
      // TODO: For now internals just loads the shaders used in 
      // a material in the internals/materials folder. Do we want 
      // to automatically load each one up?
      FIG_ASSERT(internals, "Error during AssetManager start up: Could not load internals");

      // TODO/NOTE: Color2.fmat's current vertex shader moves the z value slightly 
      // so that the collider mesh is visible and not z fighting with any geometry of the 
      // object. How to work with this properly in the future?
   }

   // intenal is a default var
   MeshHandle AssetManager::loadMesh(const std::string& path, bool internal){
      return loadMesh(path.c_str(), internal);
   }

   // intenal is a default var
   MeshHandle AssetManager::loadMesh(const char* path, bool internal){
      // TODO: For now I don't think Mesh and Materials are handled the same?
      // It kind of seems like internal doesn't affect it at all, since this 
      // would be just a direct path to the mesh whereas mats provide the shaders
      std::filesystem::path p { path };
      auto it = m_meshCache.find(p);

      if(it != m_meshCache.end()){
         return it->second;
      }

      std::unique_ptr<MeshLoader> loader = MeshLoader::createMeshLoader(p, m_device);
      Mesh mesh = loader->load(p);

      m_meshes.push_back(mesh);

      MeshHandle hMesh { m_meshes.size() - 1 };
      m_meshCache[p] = hMesh;

      return hMesh;
   }

   MeshHandle AssetManager::loadMeshFromInternalName(const std::string& name){
      return loadMeshFromInternalName(name.c_str());
   }
   MeshHandle AssetManager::loadMeshFromInternalName(const char* name){
      auto it = m_internalAssetsCache.find(InternalAssetProxy{AssetCategory::MESH, name});
      FIG_ASSERT(it != m_internalAssetsCache.end(), ("Could not find mesh with name: " + std::string(name)).c_str());

      return it->hAsset.hMesh;
   }

   // intenal is a default var
   MaterialHandle AssetManager::loadMaterial(const std::string& path, bool internal){
      return loadMaterial(path.c_str(), internal);
   }

   // intenal is a default var
   MaterialHandle AssetManager::loadMaterial(const char* path, bool internal){
      std::filesystem::path p { path };
      auto it = m_materialCache.find(p);
      if(it != m_materialCache.end()){
         return it->second;
      }

      FMATReader fmatReader {};
      FMATReader::FMATObject tmpFmat = fmatReader.read(p);
      std::filesystem::path pathPrepend { "./Resources/Shaders/" };
      if(internal){
         pathPrepend = "./Resources/internal/shaders";
      }

      FMATReader::FMATObject fmat = {
         .vsPath = pathPrepend / tmpFmat.vsPath,
         .fsPath = pathPrepend / tmpFmat.fsPath,
      };
      ShaderPipelineHandle hShaderPipeline = getOrCreateShaderPipeline(fmat);
      const std::vector<UniformReflectionMetadata>& uniforms = m_device->reflectUniforms(hShaderPipeline);

      UVarDescriptionLoader descLoader {};
      fmat.vsPath += ".json";
      fmat.fsPath += ".json";
      UVarDescriptionLoader::DescriptionSet vDescSet { };
      UVarDescriptionLoader::DescriptionSet fDescSet { };

      if(std::filesystem::exists(fmat.vsPath))
         vDescSet = descLoader.parse(fmat.vsPath);
      if(std::filesystem::exists(fmat.fsPath))
         fDescSet = descLoader.parse(fmat.fsPath);

      std::vector<Material::UniformDescription> uDescs;
      uDescs.reserve(uniforms.size());

      for(const UniformReflectionMetadata& uniform : uniforms){
         auto it = vDescSet.find(uniform.variableName);
         if(it == vDescSet.end()){
            it = fDescSet.find(uniform.variableName);
         }

         if(it == fDescSet.end()){ // not found
            uDescs.emplace_back(Material::UniformDescription{
                  .name     = std::move(uniform.variableName),
                  .data     = getDefaultData(uniform.typeDesc),
                  .widgets  = std::move(getDefaultWidgets(uniform.typeDesc)),
                  .labels   = { }
                  });

            continue; 
         }

         // A custom definition has been found
         ShaderData data = it->second.defaults.has_value() ? 
            it->second.defaults.value() : getDefaultData(uniform.typeDesc);

         // TODO: General edge cases for this function
         std::vector<std::shared_ptr<const IUniformWidget>> widgets;
         std::size_t widgetCnt = it->second.widgets.size();
         if(widgetCnt > 0){
            widgets.reserve(it->second.widgets.size());
            for(const std::string& w : it->second.widgets){
               std::shared_ptr<const IUniformWidget> wPtr = std::move(UniformVariableWidgetRegistry::instance().get(w));
               // TODO: Need to add some runtime check for release builds when this assert is compiled out
               FIG_ASSERT(wPtr, "No widget exists for this widget string")
               widgets.push_back(std::move(wPtr));
            }
         }else {
            widgets = std::move(getDefaultWidgets(uniform.typeDesc));
         }


         uDescs.emplace_back(Material::UniformDescription{
               .name        = std::move(uniform.variableName),
               .data        = data,
               .widgets     = std::move(widgets),
               .labels      = std::move(it->second.labels)
               });
      }

      m_materials.emplace_back(hShaderPipeline, uDescs);
      return MaterialHandle { m_materials.size() - 1 };
   }

   MaterialHandle AssetManager::loadMaterialFromInternalName(const std::string& name){
      return loadMaterialFromInternalName(name.c_str());
   }
   MaterialHandle AssetManager::loadMaterialFromInternalName(const char* name){
      auto it = m_internalAssetsCache.find(InternalAssetProxy{AssetCategory::MATERIAL, name});
      FIG_ASSERT(it != m_internalAssetsCache.end(), ("Could not find material with name: " + std::string(name)).c_str());

      return it->hAsset.hMat;
   }

   MaterialHandle AssetManager::duplicateMaterial(MaterialHandle hMat){
      // TODO: bounds check; What do return/assert if hMat doesn't exist?
      // Right now I am choosing to just ASSERT out, but we do need to decide what to do, 
      // and update along with the other TODOs for bounds checks here
      FIG_ASSERT(m_materials.size() > hMat.idx, "Invalid hMat");

      Material& mat = getMaterial(hMat);
      ShaderPipelineHandle hPipeline = mat.getShaderPipelineHandle();

      // build uniforms
      const std::vector<Material::UniformMetadata>& uniformMetadata = mat.getUniformMetadata();
      std::vector<Material::UniformDescription> uniformDescs;
      uniformDescs.reserve(uniformMetadata.size());

      for(const auto& uniform : uniformMetadata){
         uniformDescs.emplace_back(
            uniform.name,
            mat.getVariable(uniform.name),
            uniform.widgets,
            uniform.labels
         );
      }

      m_materials.emplace_back(hPipeline, uniformDescs);
      return MaterialHandle { m_materials.size() - 1 };
   }

   const Mesh& AssetManager::getMesh(MeshHandle hMesh) const{
      // TODO: Bounds check
      return m_meshes[hMesh.idx];
   }

   Mesh& AssetManager::getMesh(MeshHandle hMesh){
      // TODO: Bounds check
      return m_meshes[hMesh.idx];
   }

   const Material& AssetManager::getMaterial(MaterialHandle hMaterial) const{
      // TODO: Bounds check
      return m_materials[hMaterial.idx];
   }

   Material& AssetManager::getMaterial(MaterialHandle hMaterial) {
      // TODO: Bounds check
      return m_materials[hMaterial.idx];
   }

   bool AssetManager::ShaderPipelineKey::operator==(const ShaderPipelineKey& other) const{
      return fragmentPath == other.fragmentPath && 
         vertexPath == other.vertexPath;
   }

   std::size_t AssetManager::ShaderPipelineKeyHash::operator()(const ShaderPipelineKey& key) const noexcept{
      std::size_t h1 = std::hash<std::string>{}(key.vertexPath);
      std::size_t h2 = std::hash<std::string>{}(key.fragmentPath);
      return h1 ^ (h2 << 1);
   }

   ShaderPipelineHandle AssetManager::getOrCreateShaderPipeline(const FMATReader::FMATObject& fmatObject){
      ShaderPipelineKey key{
         .vertexPath = fmatObject.vsPath,
         .fragmentPath = fmatObject.fsPath,
      };

      auto it = m_shaderPipelineCache.find(key);
      if(it != m_shaderPipelineCache.end()){
         return it->second;
      }

      // TODO: Separate shader pipeline creation from shader creation
      // Or should the RenderDevice itself which is in charge of caching/separating out 
      // the vertex and fragment shaders?
      ShaderPipelineDesc desc {
         .vertex = fmatObject.vsPath,
         .fragment = fmatObject.fsPath,
         .vLayout = VertexData::getVertexLayout(),
      };

      ShaderPipelineHandle hShaderPipeline = m_device->createShaderPipeline(desc);
      m_shaderPipelineCache[key] = hShaderPipeline;

      return hShaderPipeline;
   }

   ShaderData AssetManager::getDefaultData(const ShaderTypeDescription& typeDesc){
      switch(typeDesc.primType){
         case(PrimitiveType::BOOL):
            return getDefaultDataTyped<bool>(typeDesc.primCnt, false);
         case(PrimitiveType::I32):
            return getDefaultDataTyped<int32_t>(typeDesc.primCnt, 0);
         case(PrimitiveType::FLOAT):
            return getDefaultDataTyped<float>(typeDesc.primCnt, 0.f);
         case(PrimitiveType::DOUBLE):
            return getDefaultDataTyped<double>(typeDesc.primCnt, 0.0);
         default:
            break;
      }

      FIG_UNREACHABLE("Either invalid primType or unhandled prim type");
      return { };
   }

   template<>
   ShaderData AssetManager::getDefaultDataTyped<bool>(std::size_t pCnt, bool def){
      FIG_ASSERT(pCnt == 1, "Only have support for a single bool, not a vector or array");
      return ShaderData { def };
   }

   std::vector<std::shared_ptr<const IUniformWidget>> AssetManager::getDefaultWidgets(const ShaderTypeDescription& typeDesc){
      using Widget = std::shared_ptr<const IUniformWidget>;
      std::vector<Widget> ret { };
      switch(typeDesc.primType){
         case(PrimitiveType::BOOL):
            {
               Widget checkbox = UniformVariableWidgetRegistry::instance().get("Checkbox");
               ret.insert(ret.end(), typeDesc.primCnt, checkbox);
               break;
            }
         case(PrimitiveType::I32):
            {
               Widget slider = UniformVariableWidgetRegistry::instance().get("I32Slider");
               ret.insert(ret.end(), typeDesc.primCnt, slider);
               break;
            }
         case(PrimitiveType::FLOAT):
            {
               Widget slider = UniformVariableWidgetRegistry::instance().get("FSlider");
               ret.insert(ret.end(), typeDesc.primCnt, slider);
               break;
            }
         case(PrimitiveType::DOUBLE):
            {
               Widget slider = UniformVariableWidgetRegistry::instance().get("DSlider");
               ret.insert(ret.end(), typeDesc.primCnt, slider);
               break;
            }
         default:
            FIG_UNREACHABLE("invalid or unhandled primitive type")
            break;
      }

      return std::move(ret);
   }

   bool AssetManager::loadInternals(){
      const std::filesystem::path INTERNAL_PATH { "./Resources/internal/assets.txt" };
      // TODO: think about how to define what meshes we need? Should it load all
      // meshes in the internals/meshes? How do we know which one is associated
      // with which type? Something like MeshGenerics enum with CUBE and SPHERE
      // and so on? How to know which mesh should go with a generic?
      InternalReader reader {};
      std::vector<InternalReader::InternalAssetObject>& assets = reader.read(INTERNAL_PATH);

      for(const InternalReader::InternalAssetObject& asset : assets){
         if(!validateInternalAssetObject(asset)) return false;
         m_internalAssetsCache.emplace(
            asset.name,
            asset.category,
            createAsset(asset)
         );
      }

      // TODO: Integrate with some list of mandatory defaults we need to function
      // for example cube.obj and collider
      // for now, just use below:
      if(auto it = m_internalAssetsCache
            .find(InternalAssetProxy{AssetCategory::MESH, "Cube"}); 
            it == m_internalAssetsCache.end()){
         FIG_LOG_HIGH_WARNING("Could not find cube mesh");
         return false;
      }

      if(auto it = m_internalAssetsCache
            .find(InternalAssetProxy{AssetCategory::MATERIAL, "Collider outline"}); 
            it == m_internalAssetsCache.end()){
         FIG_LOG_HIGH_WARNING("Could not find collider outline material");
         return false;
      }

      return true;
   }

   bool AssetManager::validateInternalAssetObject(const InternalReader::InternalAssetObject& obj){
      // TODO: better centralized place for these prepends. For example, this prepend 
      // is at least in a few different places. Furthermore it would be good to be able to 
      // control this from the compilation place or in some settings menu
      const std::filesystem::path p = "./Resources/internal/" + obj.path.string();
      if(!std::filesystem::exists(p)){
         FIG_LOG_HIGH_WARNING(("Could not find file: " + p.string()).c_str());
         return false;
      }

      InternalAssetProxy assetProxy { obj.category, obj.name };
      auto it = m_internalAssetsCache.find(assetProxy);
      if(it != m_internalAssetsCache.end()){
         FIG_LOG_HIGH_WARNING(("Duplicate asset for: " + obj.name).c_str());
         return false;
      }

      // TODO: Better way for communicating and checking supported types
      // See TODOs in MeshLoader.cpp 
      switch(obj.category){
         case(AssetCategory::MESH):
            {
               if(p.extension().string() != ".obj"){
                  FIG_LOG_HIGH_WARNING(("The file extension " + p.extension().string() + " is not supported for meshes.").c_str());
                  return false;
               }
               break;
            }
         case(AssetCategory::MATERIAL):
            {
               if(p.extension().string() != ".fmat"){
                  FIG_LOG_HIGH_WARNING(("The file extension " + p.extension().string() + " is not supported for meshes.").c_str());
                  return false;
               }
               break;
            }
         case(AssetCategory::UNKNOWN):
            FIG_LOG_HIGH_WARNING("Unknown AssetCategory encountered");
            return false;
         default:
            FIG_UNREACHABLE("Unhandled AssetCategory in switch statement.");
      }

      return true;
   }

   AssetHandle AssetManager::createAsset(const InternalReader::InternalAssetObject& obj){
      // TODO: There is another TODO around here somewhere about 
      // a better way to save these prepend
      const std::string& path = "./Resources/internal/" + obj.path.string();
      AssetHandle handle;
      switch(obj.category){
         case(AssetCategory::MESH):
            handle.hMesh = loadMesh(path, true);
            FIG_LOG_MESSAGE(("Created mesh asset '" + obj.name + "'").c_str());
            break;
         case(AssetCategory::MATERIAL):
            handle.hMat = loadMaterial(path, true);
            FIG_LOG_MESSAGE(("Created material asset '" + obj.name + "'").c_str());
            break;
         case(AssetCategory::UNKNOWN):
            FIG_UNREACHABLE("Unknown asset type encountered");
            break;
         default:
            FIG_UNREACHABLE("Unhandled asset type");
      }

      return handle;
   }
} // namespace Core

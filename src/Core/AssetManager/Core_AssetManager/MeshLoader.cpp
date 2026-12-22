#include "MeshLoader.h"
#include "Core_AssetManager/MeshFormats/OBJLoader.h"
#include "Core_Utils/Log.h"
#include <memory>

namespace Core{
   std::unique_ptr<MeshLoader> MeshLoader::createMeshLoader(const std::filesystem::path &path, RenderDevice* rd){
      // TODO: This one is also mentioned in AssetManager::validateInternalAssetObject function, 
      // but we need a better way to communicate and check supported file types
      if(path.extension() == ".obj"){ // .obj
         return std::make_unique<OBJLoader>(rd);
      }else{
         FIG_UNREACHABLE("Unsupported mesh type")
      }

      return nullptr;
   }
} // namespace Core

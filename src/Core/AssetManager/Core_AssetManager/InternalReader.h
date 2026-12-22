#pragma once
#include "Core_AssetManager/InternalAssets.h"
#include <filesystem>
#include <string>
#include <vector>

namespace Core{
   class InternalReader{
      public:
         struct InternalAssetObject{
            std::string             name;
            AssetCategory           category;
            std::filesystem::path   path;
         };

         std::vector<InternalAssetObject>& read(const std::filesystem::path& path);

      private: 
         std::vector<InternalAssetObject> m_assets;
   };
} // namespace Core

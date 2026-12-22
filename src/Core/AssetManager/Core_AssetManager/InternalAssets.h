#pragma once
#include <string>
#include <tuple>
#include "AssetHandles.h"

namespace Core{
   enum class AssetCategory{
      MESH,
      MATERIAL,
      UNKNOWN,
   };

   union AssetHandle{
      MeshHandle     hMesh;
      MaterialHandle hMat;
   };

   // helper struct meant for comparisons of InternalAssets based on only 
   // name and category (currently). This means the AssetHandle member is 
   // not compared
   struct InternalAssetProxy{
      AssetCategory  category;
      std::string    name;
   };

   // Internal being automatic assets that are loaded by the AssetManager at startup
   // Such as a collider meshe and shader
   // DefaultAsset could be a good way to look at it
   struct InternalAsset{
      std::string    name;
      AssetCategory  category;
      AssetHandle    hAsset;

      friend bool operator<(const InternalAsset& lhs, const InternalAsset& rhs) noexcept{
         // Sort by category first, then name
         return std::tie(lhs.category, lhs.name) < std::tie(rhs.category, rhs.name);
      }

      friend bool operator<(const InternalAsset& lhs, const InternalAssetProxy& rhs) noexcept{
         return std::tie(lhs.category, lhs.name) < std::tie(rhs.category, rhs.name);
      }

      friend bool operator<(const InternalAssetProxy& lhs, const InternalAsset& rhs) noexcept{
         return std::tie(lhs.category, lhs.name) < std::tie(rhs.category, rhs.name);
      }
   };
} // namespace Core

#include "InternalReader.h"
#include "Core_AssetManager/InternalAssets.h"
#include "Core_Utils/Log.h"
#include <fstream>

namespace Core{
   std::vector<InternalReader::InternalAssetObject>& InternalReader::read(const std::filesystem::path& path){
      // TODO Check to make sure expected format if we want

      std::ifstream fstrm { path };
      if(!fstrm.is_open()){
         FIG_UNREACHABLE(("Error opening file: " + path.string()).c_str());
      }

      std::string line;
      while(std::getline(fstrm, line)){
         std::vector<std::string> row;
         row.reserve(3);

         // TODO: check to make sure there is 3 and only 3 values/'cells' on the line
         std::stringstream sstrm (line);
         std::string cell;
         while(std::getline(sstrm, cell, ','))
            row.push_back(cell);

         // TODO: better function here than a gross ternary in the main func
         m_assets.emplace_back(row[0],
               row[1] == "MESH" ? AssetCategory::MESH : 
               row[1] == "MATERIAL" ? AssetCategory::MATERIAL : 
               AssetCategory::UNKNOWN,
               row[2]);
      }

      return m_assets;
   }
} // namespace Core

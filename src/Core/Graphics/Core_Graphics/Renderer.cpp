#include "Renderer.h"
#include "Core_Utils/Log.h"

namespace Core{

   Renderer::Renderer(RenderDevice* device, AssetManager& assetManager)
      : m_device(device)
      , m_assetManager { assetManager }
   { 
      FIG_ASSERT(m_device, "nullptr to render device");
   }


} // namespace Core

#pragma once
#include "Core_Graphics/RenderDevice.h"
#include "Core_Utils/Linear/Vector.h"
#include "Core_Graphics/ShaderPipeline.h"

namespace Core{
   // TODO: Overhaul the VertexData stuff so that it is far more flexible
   // Data for one vertex
   struct VertexData{
      static VertexLayout getVertexLayout(){
         return VertexLayout{{
            {.location = 0, .typeDesc = {.primType = PrimitiveType::FLOAT, .primCnt = 3}, .offset = 0}
         }, sizeof(VertexData)};
      }

      private:
      Linear::fvec3 position; // for sizeof();
   };

   struct Mesh{
      BufferHandle vBuf;
      BufferHandle eBuf;
      std::size_t vertexCnt;
      std::size_t elementCnt;
   };
} // namespace Core

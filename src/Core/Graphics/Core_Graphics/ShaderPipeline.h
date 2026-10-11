#pragma once
#include "ShaderData.h"
#include "Core_Utils/Linear/Matrix.h"
#include <string>
#include <vector>

namespace Core{
   struct VertexAttribute{
      int location;

      // Example: ivec3 = primType::INT32 and primCnt = 3
      ShaderTypeDescription typeDesc;
      std::size_t offset; // offset this attribute is from beginning of struct
   };

   struct VertexLayout{
      std::vector<VertexAttribute> attributes;
      std::size_t stride; // Should be just sizeof(VertexData)
   };


   struct ShaderPipelineDesc{
      std::string vertex;
      std::string fragment;
      VertexLayout vLayout; 
   };

   // TODO: Might be better to do a union approach ? would give better type safety
   // If we do union approach look at Material class and make sure these would use the same union?
   enum class StandardUniformBlock{
      FIG_CAMERA_DATA, // UniformCameraData
      NUM, // how many uniform blocks we have
   };

   // Standard default uniform block which can be expected by shaders
   // TODO: Settle on a standard set of these vars that is stable to be used 
   // as an api of sorts
   struct UniformCameraData{ // FIG_CAMERA_DATA
      Linear::fmat4 MVP; // MVP NEEDS TO BE IN COL MAJOR (?) ORDER
   };
   // Need to define also a set of vertex stuff like vertex position, UV texcoords and such
   // TODO: Update to Color4 type when implemented

} // namespace Core

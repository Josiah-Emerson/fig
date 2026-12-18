#pragma once
#include "Core_Utils/Linear/Vector.h"

namespace Core{
   struct Collider{
      // TODO: This is just to get something up and running!
      Collider();

      // NOTE/TODO: For now, these vertices are in model space relative to the center of the entity
      // min: x, y, z
      // max: x, y, z
      Linear::fvec3 mins;
      Linear::fvec3 maxes;
   };
} // namespace Core

/*
Component: 
Collider: (i.e. box/sphere/polygonal), a set of bounding points for the box/polygon, but for sphere just a radius
FOR NOW, AABB
*/

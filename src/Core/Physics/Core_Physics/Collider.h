#pragma once

namespace Core{
   enum class ColliderType{
      CUBE,
   };

   class Collider{
      public:
         Collider();
         virtual ~Collider() { }

         virtual ColliderType getType() const = 0;
   };


   class CubeCollider : public Collider{
      public:
         CubeCollider() { }

         ColliderType getType() const override { return ColliderType::CUBE; }
   };
} // namespace Core

/*
Component: 
Collider: (i.e. box/sphere/polygonal), a set of bounding points for the box/polygon, but for sphere just a radius
FOR NOW, AABB
*/

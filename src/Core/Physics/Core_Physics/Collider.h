#pragma once
#include "Core_Utils/Linear/Vector.h"
#include "Core_Utils/Log.h"

namespace Core{
   struct CubeCollider{
      Linear::fvec3 m_mins;
      Linear::fvec3 m_maxes;

      void update(const Linear::fvec3& pos, const Linear::fvec3& rot, const Linear::fvec3& scale);
   };

   // NOTE: A tagged union is used here because 
   // std::variant is not a POD, and thus fails 
   // triv copy & standard layout check
   struct Collider{
      enum class Type{
         CUBE,
      };

      Type type;
      union{
         CubeCollider cube;
      };

      // TODO/NOTE: One for each collider type
      static Collider make(CubeCollider c);

      template <typename F>
      decltype(auto) visit(F&& f) { return visit_impl(*this, f); }

      template <typename F>
      decltype(auto) visit(F&& f) const { return visit_impl(*this, f); }

      // updates the underlying members based on the entity's position, rotation and scale in worldspace
      void update(const Linear::fvec3& pos, const Linear::fvec3& rot, const Linear::fvec3& scale);
      /* 
       * float area() const {
       *    return visit([](const auto& collider) { return collider.area(); });
       * }
       * If a type lacks the area() function we should get a compiler error
       */
   private: 
      // Self deduces to either Collider or const Collider
      template <typename Self, typename F>
      static decltype(auto) visit_impl(Self& self, F& f);
   };

   template <typename Self, typename F>
   decltype(auto) Collider::visit_impl(Self& self, F& f) {
      switch(self.type){
         case(Type::CUBE):
            return f(self.cube);
         default:
            FIG_UNREACHABLE("Unhandled collider type");
      }
   }
} // namespace Core

/*
Component: 
Collider: (i.e. box/sphere/polygonal), a set of bounding points for the box/polygon, but for sphere just a radius
FOR NOW, AABB
*/

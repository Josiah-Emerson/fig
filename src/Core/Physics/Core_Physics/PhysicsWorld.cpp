#include "PhysicsWorld.h"
#include "Core_Utils/Log.h"

namespace Core{
   PhysicsWorld::PhysicsWorld() { }

   // TODO: See the one in the header file, but this is just temporary for some results
   bool intersects(const Collider& a_, const Collider& b_){
      FIG_ASSERT(a_.type == Collider::Type::CUBE, "a_ is not a collider of type CUBE");
      FIG_ASSERT(b_.type == Collider::Type::CUBE, "a_ is not a collider of type CUBE");

      const CubeCollider& a = a_.cube;
      const CubeCollider& b = b_.cube;

      return   (a.m_mins[0] <= b.m_maxes[0] && a.m_maxes[0] >= b.m_mins[0]) && 
               (a.m_mins[1] <= b.m_maxes[1] && a.m_maxes[1] >= b.m_mins[1]) && 
               (a.m_mins[2] <= b.m_maxes[2] && a.m_maxes[2] >= b.m_mins[2]);
   }
} // namespace Core

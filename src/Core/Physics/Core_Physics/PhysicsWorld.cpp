#include "PhysicsWorld.h"

namespace Core{
   PhysicsWorld::PhysicsWorld() { }

   void PhysicsWorld::updateEntities(PhysicsWorldView& view, float dt){
      const float g = -9.81; // m/s
      const float dt_seconds = dt / 1000;
      for(auto& [rigbody, trans] : view){
         // update velocity and then position
         rigbody.val[1] += g * dt_seconds;

         trans.val.position += (rigbody.val*dt_seconds) ;
      }
   }
} // namespace Core

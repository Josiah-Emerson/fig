#include "PhysicsWorld.h"

namespace Core{
   PhysicsWorld::PhysicsWorld() { }

   void PhysicsWorld::updateEntities(PhysicsWorldView& view, float dt){
      const float speed = 1.f; // 1 unit per second
      for(auto&& [trans] : view){
         trans.val.position[1] -= speed * dt / 1000;
      }
   }
} // namespace Core

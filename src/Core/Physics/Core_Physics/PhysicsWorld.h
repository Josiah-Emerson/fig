#pragma once
#include "Core_ECS/Components.h"
#include "Core_ECS/RegistryView.h"
#include "Core_ECS/SortedRegistry.h"

namespace Core{
   class PhysicsWorld{
      public:
         PhysicsWorld();

         template<typename U, typename C, typename... T>
         // TODO: For better error messaging can add a:
         // requires (Concepts::is_in_pack) for all the types I want
         void step(SortedRegistry<U, C, ComponentPack<T...>>& reg, float dt);
   };

   template<typename U, typename C, typename... T>
   void PhysicsWorld::step(SortedRegistry<U, C, ComponentPack<T...>>& reg, float dt){
      const float G = -9.81; // m/s
      const float DT_SECONDS = dt / 1000;
      const float G_DT = G * DT_SECONDS;

      for(auto& [id, rb, transform ] : RegistryView<RigidBodyComponent, TransformComponent> {reg}){
         rb.val[1] += G_DT;
         transform.val.position += rb.val * DT_SECONDS;
      }
   }
} // namespace Core

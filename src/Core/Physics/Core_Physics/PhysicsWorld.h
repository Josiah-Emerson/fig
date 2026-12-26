#pragma once
#include "Core_ECS/Components.h"
#include "Core_ECS/RegistryView.h"
#include "Core_ECS/SortedRegistry.h"
#include "Core_Utils/Log.h"

namespace Core{
   // TODO: Figure out where to actually put this function, but for now its fine
   bool intersects(const Collider& a, const Collider& b);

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

      for(auto& [id, rb, transform] : RegistryView<RigidBodyComponent, TransformComponent> {reg}){
         rb.val[1] += G_DT;
         transform.val.position += rb.val * DT_SECONDS;

      }
      // update colliders
      for(auto& [id, collider, transform] : RegistryView<ColliderComponent, TransformComponent> { reg }){
         // TODO: A) Not sure if this is the best way to do things, but for now it is fine
         // TODO: B) I think it would be good to add a hasComponent function in the registry
         // TODO: C) Where to put this? For example if we put it in the below loop, then it will 
         // not update all entities before runing calculations on those colliders
         collider.val.collider.update(transform.val.position, transform.val.rotation_ccw, transform.val.scale);
      }

      // Check collisions
      for(auto& [id, collider, transform] : RegistryView<ColliderComponent, TransformComponent> { reg }){
         for(auto& [id_inner, collider_inner, transform_inner] : RegistryView<ColliderComponent, TransformComponent> { reg }){
            if(id == id_inner)
               continue;

            // TODO: would be cool to add an overlaod for collider which automatically converts a ColliderComponent 
            // to a Collider object when asked
            FIG_ASSERT(!intersects(collider.val.collider, collider_inner.val.collider), "COLLISION");
         }
      }

   }
} // namespace Core

#pragma once
#include "Core_ECS/Components.h"
#include "Core_ECS/RegistryView.h"

namespace Core{
   class PhysicsWorld{
      public:
         // TODO: see yap.txt, but add like RigidBody OR StaticBody
         using PhysicsWorldView = RegistryView<RigidBodyComponent, TransformComponent>;

         PhysicsWorld();

         void updateEntities(PhysicsWorldView& view, float dt);
   };
} // namespace Core

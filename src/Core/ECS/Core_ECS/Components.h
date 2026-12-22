#pragma once
#include "Core_Physics/Collider.h"
#include "Core_Utils/Log.h"
#include "Core_Utils/Concepts.h"
#include "Core_Utils/Linear/Vector.h"
#include "Core_Utils/Types.h"
#include "Core_AssetManager/AssetManager.h"

namespace Core{
   // TODO/NOTE: THIS IS JUST HERE FOR A TEMPORARY PLACEHOLDER WHILE I DONT WANT TO 
   // IMPLEMENT A COMPARE THING
   struct tempComperand{
      bool operator==(const tempComperand& other) const{
         static bool w = true;
         if(w){
            FIG_LOG_MEDIUM_WARNING("Use of temp function");
            w = false;
         }

         return true;
      }
   };

   struct tempCompare{
      bool operator()(const tempComperand& lhs, const tempComperand& rhs) const{
         static bool w = true;
         if(w){
            FIG_LOG_MEDIUM_WARNING("Use of temp function");
            w = false;
         }

         return lhs == rhs;
      }
   };
   template<typename T, typename Tag>
   requires(Concepts::is_triv_copy_and_std_lay_v<T>)
   struct Component{
      using Type = T;
      T val;

      // references 
      operator T&() { return val; }
      operator const T&() const { return val; }

      // pointers 
      operator T*() { return &val; }
      operator const T*() const { return &val; }

      bool operator==(const Component<T, Tag>& other) const { return this->val == other.val;};
   };

   struct Transform{
      Linear::fvec3 position      {0, 0, 0}; // Position in world coordinates
      Linear::fvec3 rotation_ccw  {0, 0, 0}; // CCW rotation around the world x, y and z axes
      Linear::fvec3 scale         {1, 1, 1}; // Scale of each of the axes
   };

   struct _Collider {
      _Collider(AssetManager& assetManager)
      {
         // TODO: Will need to change this up a bit,
         // but for now is fine since we only have 1 type, 
         // and are trying to test the asset manager
         collider = new CubeCollider;

         materialHandle = assetManager.loadMaterialFromInternalName("Collider outline");
         meshHandle = assetManager.loadMeshFromInternalName("Cube");
      }
      // TODO: MEMORY LEAKKKK
      /*
      ~_Collider(){
         delete collider;
      }
      */

      // TODO: when we figure out the owning scheme better, we may want something other than raw pointer
      Collider*       collider; 
      MaterialHandle materialHandle; // TODO: change this to like hMat or somethign to be consistent
      MeshHandle     meshHandle; // TODO: Same as above
   };

   struct TransformTag {};
   struct ColorTag {};
   struct RigidBodyTag {};
   struct MeshTag {};
   struct MaterialTag {};
   struct ColliderTag {};

   using TransformComponent   = Component<Transform, TransformTag>;
   using Color3Component      = Component<Color3, ColorTag>;
   using RigidBodyComponent   = Component<Linear::fvec3, RigidBodyTag>;
   using MeshComponent        = Component<MeshHandle, MeshTag>;
   using MaterialComponent    = Component<MaterialHandle, MaterialTag>;
   using ColliderComponent    = Component<_Collider, ColliderTag>;

   template<typename... Components> 
   requires(Concepts::is_instance_of_template_v<Components, Component> && ...)
   struct ComponentPack {};

} // namespace Core

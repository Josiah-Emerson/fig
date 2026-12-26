#include "Collider.h"
#include "Core_Utils/Linear/MatrixTransform.h"
#include <algorithm>

namespace Core{

   void CubeCollider::update(const Linear::fvec3& pos, const Linear::fvec3& rot, const Linear::fvec3& scale){
      auto M = Linear::modelMatrix(pos, rot, scale);
      m_maxes = m_mins = Linear::fvec3 { 0 };

      // get each direction
      float length = 1; // 1/-1 for unit vector
      for(std::size_t i { 0 }; i < 6; ++i){
         const std::size_t IDX = i % 3;
         Linear::fvec4 unit { 0 };
         unit[IDX] = length;

         auto res = M * unit;
         // TODO: Not sure if rotation screws this up, but I feel like 
         // the only axis/direction which will be affected is the direction 
         // the unit vector is pointing?
         m_maxes[IDX] = std::max(m_maxes[IDX], res[IDX]);
         m_mins[IDX] = std::min(m_mins[IDX], res[IDX]);

         if(i == 2)
            length = -1;
      }
   }

   Collider Collider::make(CubeCollider c){
      return Collider {
         .type = Type::CUBE,
         .cube = c,
      };
   }

   void Collider::update(const Linear::fvec3& pos, const Linear::fvec3& rot, const Linear::fvec3& scale){
      return visit([&](auto& collider){
         return collider.update(pos, rot, scale);
      });
   }
} // namespace Core

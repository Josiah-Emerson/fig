#pragma once
#include "Core_Utils/Concepts.h"
#include "Core_Utils/Log.h"
#include "Core_Utils/Types.h"
#include "SortedRegistry.h"
#include "Components.h"
#include <cstddef>
#include <tuple>
#include <type_traits>

// A way to obtain a view into a SortedRegistry
// Returns the EntityID and the pack of components requested
// NOTE: This can cost a decent amount of memory because it stores a tuple of references to all elements 
// per entity. Likely saves on time though (not sure if constructing these refs are expensive) compared to 
// previous approach of just storing entity IDs that match the view conditions and then use a callback to 
// fetch the value.
// NOTE: This view is invalidated if the underlying pools of the registry need to reallocate or move any 
// entity's data

namespace Core{
   template<typename... VT>
   struct RegistryViewReferenceProxy{
      std::tuple<EntityID, VT&...> refs;

      explicit RegistryViewReferenceProxy(std::tuple<EntityID, VT&...> r) 
         : refs{ r } 
      { }

      RegistryViewReferenceProxy(const RegistryViewReferenceProxy&) = default;
      RegistryViewReferenceProxy& operator=(const RegistryViewReferenceProxy&) = delete;
   };

   template<std::size_t I, typename... VT>
   auto& get(RegistryViewReferenceProxy<VT...>& proxy){
      return std::get<I>(proxy.refs); // VT&
   }

   template<std::size_t I, typename... VT>
   const auto& get(const RegistryViewReferenceProxy<VT...>& proxy){
      return std::get<I>(proxy.refs); // const VT&
   }
} // namespace Core

namespace std{
   // NOTE: + 1 to account for EntityID at the beginning of tuple
   template<typename... VT>
   struct tuple_size<Core::RegistryViewReferenceProxy<VT...>> : std::integral_constant<std::size_t, sizeof...(VT) + 1> 
   { };

   template<std::size_t I, typename... VT>
   struct tuple_element<I, Core::RegistryViewReferenceProxy<VT...>>{
      using type = std::tuple_element_t<I, std::tuple<Core::EntityID, VT...>>; // VT mot VT&
   };

} // namespace std

namespace Core{
   template<typename... VT>
   class RegistryView{
      public:
         using Entry          = RegistryViewReferenceProxy<VT...>;
         using iterator       = typename std::vector<Entry>::iterator;
         using const_iterator = typename std::vector<Entry>::const_iterator;

         template<typename U, typename C, typename... RT>
         requires((Concepts::is_in_pack<VT, RT...> && ...))
         RegistryView(SortedRegistry<U, C, ComponentPack<RT...>>& reg);

         template<typename U, typename C, typename... RT>
         requires((Concepts::is_in_pack<VT, RT...> && ...))
         RegistryView(const SortedRegistry<U, C, ComponentPack<RT...>>& reg);

         // SortedRegistry does not match the types for this view (empty view returned)
         template<typename U, typename C, typename... RT>
         RegistryView(SortedRegistry<U, C, ComponentPack<RT...>>& reg);

         iterator       begin()        { return m_entries.begin(); }
         const_iterator begin()  const { return m_entries.begin(); }

         iterator       end()          { return m_entries.end(); }
         const_iterator end()    const { return m_entries.end(); }

         std::size_t    size()   const { return m_entries.size(); }

      private: 
         // returns the index of the pool with the least amount of entities in the registry
         // to be used with visitAt
         template<typename U, typename C>
         std::size_t smallestPoolIndex(const std::tuple<SortedComponentPool<VT, C, U>&...>& pools);

         // because we can't do std::get<idx>() on a run-time idx
         // General for more than enough than is needed here
         // Should only be called with I = 0, unless you know what you want
         // Calls function f on the pool indexed at idx in the tuple pools
         template<std::size_t I = 0, typename Pools, typename F>
         void visitAt(Pools&& pools, std::size_t idx, F&& f);


      private: 
         std::vector<Entry> m_entries;
   };

   template<typename... VT>
   template<typename U, typename C, typename... RT>
   requires((Concepts::is_in_pack<VT, RT...> && ...))
   RegistryView<VT...>::RegistryView(SortedRegistry<U, C, ComponentPack<RT...>>& reg){
      // Find which pools of type VT has the smallest list of entities
      using Pools = std::tuple<SortedComponentPool<VT, C, U>&...>;
      Pools pools { reg.template getPool<VT>()... };

      std::size_t idx = smallestPoolIndex(pools);

      visitAt(pools, idx, 
            [&](auto& smallestPool){
               m_entries.reserve(smallestPool.size());
               for(EntityID id : smallestPool.getEntityList()){
                  std::apply(
                     [&](auto&... pool){
                        if((pool.contains(id) && ...))
                           m_entries.emplace_back(std::tuple_cat(
                                    std::make_tuple(id), 
                                    std::tuple<VT&...> { pool.id(id)... }));
                  }, pools);
               }
            });
   }

   template<typename... VT>
   template<typename U, typename C, typename... RT>
   requires((Concepts::is_in_pack<VT, RT...> && ...))
   RegistryView<VT...>::RegistryView(const SortedRegistry<U, C, ComponentPack<RT...>>& reg){
      // Find which pools of type VT has the smallest list of entities
      using Pools = std::tuple<SortedComponentPool<VT, C, U>&...>;
      const Pools pools { reg.template getPool<VT>()... };

      std::size_t idx = smallestPoolIndex(pools);

      visitAt(pools, idx, 
            [&](auto& smallestPool){
               m_entries.reserve(smallestPool.size());
               for(EntityID id : smallestPool.getEntityList()){
                  std::apply(
                     [&](auto&... pool){
                        if((pool.contains(id) && ...))
                           m_entries.emplace_back(std::tuple<EntityID, VT&...>{ id, pool.id(id)... });
                           // m_entries.emplace_back(id, std::tuple<VT&...>{ pool.id(id)... });
                  }, pools);
               }
            });
   }

   template<typename... VT>
   template<typename U, typename C, typename... RT>
   RegistryView<VT...>::RegistryView(SortedRegistry<U, C, ComponentPack<RT...>>& reg)
      : m_entries { }
   { }

   template<typename... VT>
   template<typename U, typename C>
   std::size_t RegistryView<VT...>::smallestPoolIndex(const std::tuple<SortedComponentPool<VT, C, U>&...>& pools){
      using Pools = std::tuple<SortedComponentPool<VT, C, U>&...>;
      constexpr std::size_t N = std::tuple_size_v<Pools>;
      std::array<std::size_t, N> poolSizes;
      std::apply(
            [&poolSizes](auto&... args){
               poolSizes = { args.size()... };
            }, pools);

      std::size_t idx { 0 };
      std::size_t min = poolSizes[0];
      for(std::size_t i { 1 }; i < N; ++i){
         if(poolSizes[i] < min){
            min = poolSizes[i];
            idx = i;
         }
      }

      return idx;
   }

   template<typename... VT>
   template<std::size_t I, typename Pools, typename F>
   void RegistryView<VT...>::visitAt(Pools&& pools, std::size_t idx, F&& f){
      constexpr std::size_t N = std::tuple_size_v<std::decay_t<Pools>>; // no specialization for a std::tuple<T...>&
      if constexpr (I < N){
         if(I == idx)
            std::forward<F>(f)(std::get<I>(std::forward<Pools>(pools)));
         else 
            visitAt<I + 1>(std::forward<Pools>(pools), idx, std::forward<F>(f));
      } else{
         // TODO: Repalce this if needed
         std::string msg = "tuple size: ";
         msg += std::to_string(N) + ", attempted index: " + std::to_string(I);
         FIG_UNREACHABLE(msg.c_str());
      }
   }

} // namespace Core


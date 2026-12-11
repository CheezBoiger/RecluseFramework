//
#pragma once

#include "Recluse/Types.hpp"
#include "Recluse/Arch.hpp"
#include "Recluse/Algorithms/Common.hpp"
#include "Recluse/Memory/Allocator.hpp"
#include "Recluse/Structures/RBTree.hpp"

#include <unordered_map>

namespace Recluse {


template<typename key_t, typename value_t, typename comparator = CompareLess<key_t>, typename allocator_type = allocator_t<malloc_strategy_t>>
class hash_map
{
private:
    struct pair_t
    {
        key_t     key;
        value_t   value;
    };

    struct pair_compare
    {
        Bool operator() (const pair_t& lh, const pair_t& rh) const 
        {
            return lh.key <= rh.key;
        }
    };


    struct pair_eq_t
    {
        Bool operator() (const pair_t& lh, const pair_t& rh) const
        {
            return (lh.key == rh.key) && (lh.value == rh.value);
        }
    };
public:

    typedef key_t&                    key_ref_t;
    typedef const key_t&              const_key_ref_t;
    typedef value_t&                  value_ref_t;
    typedef const value_t&            const_value_ref_t;

    HashMap() {}

    void        insert(const_key_ref_t key, const_value_ref_t value);
    void        remove(const_key_ref_t key, const_value_ref_t value);

    void        lookup(const_key_ref_t key);
private:

    SizeT       m_totalSize;
    SizeT       m_numObjects;

    allocator_type  m_allocator;
    comparator  m_compare;

    // Table with pairs.
    RBTree<Pair, PairCompare, PairEqual>* m_table;
};


// Map container is a helper class to the std unordered map.
// This serves an ADT for easier access.
template<class K, class V, class MapType = std::unordered_map<K, V>>
class MapContainer
{
    typedef V*              Iterator;
    typedef const V*        ConstIterator;
    typedef V&              Reference;
    typedef const V&        ConstReference;
public:
    MapContainer(MapType* keys = nullptr)
        : pMap(keys)
    {
    }

    Bool                        isValid() const { return pMap ? true : false; }

    MapType&   get() { return (*pMap); }
   
    Reference                   operator[](K i) { return (*pMap)[i]; }
    ConstReference              operator[](K i) const { return (*pMap)[i]; }
        
private:
    MapType* pMap;
};
} // Recluse 
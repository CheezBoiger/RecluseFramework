//
#pragma once

#include <Recluse/Structures/LinkedList.hpp>
#include <Recluse/Structures/HashMap.hpp>
#include <Recluse/Structures/HashTable.hpp>

namespace Recluse {

template<typename key_t, typename data_t>
class lru_cache {
public:
    
private:
    single_linked_list<fixed_unordered_map<key_t, data_t>::iterator> iterator_list;
    fixed_unordered_map<key_t, data_t> cache;
}; // LruCache
} // Recuse
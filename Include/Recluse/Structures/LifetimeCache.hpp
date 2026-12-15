//
#pragma once

#include "Recluse/Types.hpp"

#include "Recluse/Memory/Allocator.hpp"

#include <memory>
#include <stdexcept>
#include <type_traits>
#include <unordered_map>
#include <utility>

namespace Recluse {


// Lifetime cache manages the lifetime of objects based on a time tick. The tick is updated manually,
// but is used to determine the age of the objects that are contained. In the case of graphics, for each
// frame, we tick once and check the oldest resources, if it needs to be cleaned up. Any recently accessed
// resources are tagged to the recent tick, and pushed to the top of the list, which will then sort the oldest
// to the bottom. Any untagged resources, are left with the last tick they were accessed with, to which the last
// resource is cleaned up first.
template<typename key_type, typename object_type, typename allocator_type = malloc_allocator_t,
    typename allocator_storage = allocator_type&>
class lifetime_cache
{
    // Lifetime node holds onto the data, as well as the key and age.
    // The age is tagged, every time it is accessed, to the current tick of this lifetime container.
    // Once tagged, it will be pushed to the top of the list as recently accessed.
    struct node_t
    {
        object_type     data;
        U32             age;
        key_type        key;
        struct node_t*  next;
        struct node_t*  prev;

        node_t(key_type key, object_type&& data = object_type())
            : data(std::move(data))
            , age(0)
            , key(key)
            , next(nullptr)
            , prev(nullptr)
        { }

        node_t(const key_type& key, const object_type& data, U32 age)
            : data(data)
            , age(age)
            , key(key)
            , next(nullptr)
            , prev(nullptr)
        { }
    };
public:

    lifetime_cache(allocator_type& allocator = allocator_type())
        : m_allocator(allocator)
        , m_root(nullptr)
        , m_tail(nullptr)
        , m_nodes(0)
        , m_tick(0)
    { }

    lifetime_cache(const lifetime_cache& other)
        : m_allocator(other.m_allocator)
        , m_root(nullptr)
        , m_tail(nullptr)
        , m_nodes(0)
        , m_tick(other.m_tick)
    {
        copy_nodes(other);
    }

    lifetime_cache(lifetime_cache&& other)
        : m_cache_map(std::move(other.m_cache_map))
        , m_allocator(move_allocator(other))
        , m_root(other.m_root)
        , m_tail(other.m_tail)
        , m_nodes(other.m_nodes)
        , m_tick(other.m_tick)
    {
        other.m_cache_map.clear();
        other.m_root = nullptr;
        other.m_tail = nullptr;
        other.m_nodes = 0;
        other.m_tick = 0;
    }

    lifetime_cache& operator=(const lifetime_cache& other)
    {
        if (this != &other)
        {
            clear();
            m_allocator = other.m_allocator;
            m_tick = other.m_tick;
            copy_nodes(other);
        }
        return *this;
    }

    lifetime_cache& operator=(lifetime_cache&& other)
    {
        if (this != &other)
        {
            clear();
            m_cache_map = std::move(other.m_cache_map);
            m_allocator = move_allocator(other);
            m_root = other.m_root;
            m_tail = other.m_tail;
            m_nodes = other.m_nodes;
            m_tick = other.m_tick;

            other.m_cache_map.clear();
            other.m_root = nullptr;
            other.m_tail = nullptr;
            other.m_nodes = 0;
            other.m_tick = 0;
        }
        return *this;
    }

    ~lifetime_cache()
    {
        clear();
    }

    // For each object in the cache. This will iterate through all objects.
    template<typename func_t>
    void for_each(func_t func)
    {
        node_t* current = m_root;
        while (current)
        {
            func(current->key, current->data);
            current = current->next;
        }
    }

    // Clear the resource cache. Mainly used if we need to clear all resources from this container.
    // Fully wipes out the structure.
    void clear()
    {
        node_t* current = m_root;
        while (current)
        {
            node_t* next = current->next;
            current->~node_t();
            operator delete (current, &m_allocator);
            current = next;
        }
        m_cache_map.clear();
        m_root = nullptr;
        m_tail = nullptr;
        m_nodes = 0;
    }

    // Update the age tick for this container.
    void update_tick() { m_tick += 1; }

    // Checks the last resource, and destroys it if the age is too old.
    template<typename delete_func_t>
    void check(U32 numChecks, U32 ageGap, delete_func_t delete_func)
    {
        if (!empty())
        {
            U32 idx = 0;
            while (idx < numChecks)
            {
                node_t* tail = m_tail;
                const U32 tick = m_tick;
                const U32 ageRate = tick - tail->age;
                if (tail && (ageRate >= ageGap))
                {
                    // Assign tail to its previous node.
                    m_tail = tail->prev;
                    // Cut off the tail of the linked list.
                    if (tail != m_root)
                    {
                        tail->prev->next = nullptr;
                    }
                    else
                    {
                        // If it is the root, we must null both root and tail.
                        m_root = nullptr;
                        m_tail = nullptr;
                    }
                    // Delete the data, destroy the isolated node,
                    // and decrement the number of nodes in the linked list.
                    delete_func(tail->key, tail->data);
                    // Don't forget to erase the mapped portion too.
                    m_cache_map.erase(tail->key);
                    tail->~node_t();
                    operator delete (tail, &m_allocator);
                    m_nodes -= 1;
                }
                else
                {
                    // Break from the loop if we didn't delete the tail, this means it is still the oldest, and not 
                    // deleted, so no point in trying the next node.
                    break;
                }
                // Increment the check index.
                ++idx;
            }
        }
    }

    Bool contains(key_type key) const
    {
        return (m_cache_map.find(key) != m_cache_map.end());
    }

    // Check if an object with the input key, already exists in this 
    // cache. True if the key-object pair exists. False otherwise.
    Bool in_cache(key_type key) const
    {
        return contains(key);
    }

    // Refers to a resource in the cache.
    // Call this function first, before insert() to ensure we aren't creating 
    // duplicates.
    object_type& refer(key_type key)
    {
        auto it = m_cache_map.find(key);
        if (it != m_cache_map.end())
        {
            push_front(it->second);
            return it->second->data;
        }
        throw std::out_of_range("lifetime_cache::refer: key not found");
    }

    // Inserts a new object into this container. Note that this will
    // blindly create a new resource in this container, so be sure to 
    // call refer() first, before inserting.
    object_type& insert(key_type key, object_type&& data)
    {
        // We need to create a new entry.
        node_t* node = new (&m_allocator) node_t(key);
        node->key = key;
        node->age = m_tick;
        node->data = std::move(data);
        if (!m_root)
        {
            // No root, means this is the first entry.
            m_root = node;
            m_tail = node;
        }
        else
        {
            // Push the node to the front of the list.
            push_front(node);
        }
        m_cache_map.insert(std::make_pair(key, node));
        m_nodes += 1;
        push_front(node);
        return m_cache_map[key]->data;
    }

    // Check if the cache is empty, no existing nodes in this container.
    Bool empty() const { return (m_nodes == 0); }

private:
    static allocator_storage move_allocator(lifetime_cache& other)
    {
        if constexpr (std::is_reference<allocator_storage>::value)
            return other.m_allocator;
        else
            return std::move(other.m_allocator);
    }

    void copy_nodes(const lifetime_cache& other)
    {
        try
        {
            for (const node_t* source = other.m_root; source; source = source->next)
            {
                node_t* node = new (&m_allocator) node_t(source->key, source->data, source->age);
                node->prev = m_tail;
                if (m_tail)
                    m_tail->next = node;
                else
                    m_root = node;
                m_tail = node;
                m_cache_map.emplace(node->key, node);
                ++m_nodes;
            }
        }
        catch (...)
        {
            clear();
            throw;
        }
    }

    // Push node to the front of the linked list.
    // This will perform an inplace move, which has no performance impact.
    void push_front(node_t* node)
    {
        if (!node) return;
        // Tag this node to the current tick.
        // If it is already root, ignore this call.
        // If not root, push this node to the front.
        node->age = m_tick;
        if (node != m_root)
        {
            // Assign the prev and next nodes of this node, to eachother.
            // This will isolate our current node.
            node_t* prev = node->prev;
            node_t* next = node->next;
            if (prev)
            {
                // Assign previous to the next node after this node,
                // Then check if this node is tail. If so, assign tail to previous.
                prev->next = next;
                if (node == m_tail)
                    m_tail = prev;
            }
            if (next)
                next->prev = prev;
            // Now push the node to the top.
            node->prev = nullptr;
            node->next = m_root;
            m_root->prev = node;
            m_root = node;
        }
    }
    // Map cache, used for O(1) access. Only holds onto weak references of the node.
    // Actual data is stored in linked list.
    std::unordered_map<key_type, node_t*> m_cache_map;
    allocator_storage       m_allocator;
    // The link list data structure. Houses the actual node and data associated. Has poor cache locality,
    // but might not be totally bad since we aren't iterating through all resources sequentially. Still though,
    // it might be worth exploring an array type of data structure.
    node_t*                 m_root;
    node_t*                 m_tail;
    U32                     m_nodes;

    // Cache tick, used to determine the current state of the cache, and to check the age gap of 
    // any resources not accessed after a while.
    U32                     m_tick;
};
} // Recluse
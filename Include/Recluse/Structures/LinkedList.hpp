// 
#pragma once

#include <Recluse/Types.hpp>
#include <Recluse/Algorithms/Common.hpp>
#include <Recluse/Memory/Allocator.hpp>

#include <initializer_list>

namespace Recluse {


template<typename type_t, typename type_eq_t = compare_equal<type_t>, typename alloc_t = allocator_t<malloc_strategy_t>,
    typename alloc_storage = alloc_t&>
class single_linked_list
{
    struct node_t
    {
        struct node_t*      next;
        type_t              data;
    };

    struct iterator {
    private:
        node_t* current;
    public:
        iterator(node_t* node) : current(node) {}
        type_t& operator*() { return current->data; }
        iterator& operator++() { current = current->next; return *this; }
        bool operator!=(const iterator& other) const { return current != other.current; }
        bool operator==(const iterator& other) const { return current == other.current; }
    };

public:

    typedef type_t* type_ptr_t;
    typedef type_t& type_ref_t;
    typedef const type_t* const_type_ptr_t;
    typedef const type_t& const_type_ref_t;

    single_linked_list(alloc_t& allocator = alloc_t()) 
        : m_num_nodes(0)
        , m_root(nullptr)
        , allocator(allocator) { }
    ~single_linked_list() { clear(); }

    single_linked_list(const single_linked_list& other) {
        if (!other.empty()) {
            for (iterator it = other.begin(); it != other.end(); ++it) {
                push_back(*it);
            }
        }
    }

    single_linked_list& operator=(const single_linked_list& other) {
        if (!other.empty()) {
            for (iterator it = other.begin(); it != other.end(); ++it) {
                push_back(*it);
            }
        }
        return (*this);
    }

    single_linked_list(single_linked_list&& other)
        : m_num_nodes(other.m_num_nodes)
        , m_root(other.m_root)
        , allocator(std::move(other.allocator)) {
        other.m_num_nodes = 0;
        other.m_root = nullptr;
        other.allocator = {};
    }

    single_linked_list& operator=(single_linked_list&& other) {
        m_root = other.m_root;
        m_num_nodes = other.m_num_nodes;
        allocator = std::move(other.allocator);
        return (*this);
    }

    // Pushes a new node to the front of the list.
    // Returns a reference to the data of the node that was pushed.
    type_t& push_front(const type_t& data) {
        node_t* node = nullptr;
        if (!m_root) {
            m_root = (node_t*)allocator.allocate(sizeof(node_t));
            m_root->data = data;
            m_root->next = nullptr;
            node = m_root;
        } else {
            node_t* new_node = (node_t*)allocator.allocate(sizeof(node_t));
            new_node->data = data;
            new_node->next = m_root;
            m_root = new_node;
            node = m_root;
        }
        m_num_nodes++;
        return node->data;
    }

    // Pushes a new node to the back of the list.
    type_t& push_back(const type_t& data) {
        node_t* node = nullptr;
        if (!m_root) {
            m_root = (node_t*)allocator.allocate(sizeof(node_t));
            m_root->data = data;
            m_root->next = nullptr;
            node = m_root;
        } else {
            struct node_t* trav = m_root;
            while (trav->next) {
                trav = trav->next;
            }
            // We hit the last node.
            trav->next = (node_t*)allocator.allocate(sizeof(node_t));
            trav->next->data = data;
            trav->next->next = nullptr;
            node = trav->next;
        }
        m_num_nodes++;
        return node->data;
    }

    bool contains(const type_t& obj) const {
        if (empty()) return false;
        node_t* trav = m_root;
        while (trav) {
            if (cmp_eq(trav->data, obj)) return true;
            trav = trav->next;
        }
        return false;
    }

    bool remove(const type_t& obj) {
        if (empty()) return false;
        node_t* trav = m_root;
        node_t* prev = nullptr;
        while (trav) {
            if (cmp_eq(trav->data, obj)) {
                if (!prev) {
                    // We are at the root.
                    m_root = trav->next;
                }
                else {
                    prev->next = trav->next;
                }
                allocator.free(trav);
                --m_num_nodes;
                return true;
            }
            prev = trav;
            trav = trav->next;
        }
        return false;
    }

    iterator at(size_t idx) const {
        if (idx >= m_num_nodes) return end();
        node_t* node = m_root;
        size_t i = 0;
        while (i != idx) {
            node = node->next;
        }
        return iterator(node);
    }

    iterator operator[](size_t idx) const {
        return at(idx);
    }

    void clear() { 
        node_t* node = m_root;
        while (node) {
            node_t* temp = node;
            node = node->next;
            allocator.free(temp);
        }
        allocator.reset();
        m_num_nodes = 0;
        m_root = nullptr;
    }

    size_t get_current_size() const { return m_num_nodes; }
    size_t size() const { return get_current_size(); }
    bool empty() const { return (size() == 0); }
    iterator begin() const { return iterator(m_root); }
    iterator end() const { return iterator(nullptr); }

private:
    size_t      m_num_nodes;
    node_t*     m_root;
    type_eq_t   cmp_eq;
    alloc_storage allocator;
};

template<typename type_t, typename type_eq_t = compare_equal<type_t>, typename alloc_t = allocator_t<malloc_strategy_t>>
class double_linked_list
{
public:
private:
};

template<typename type_t, U32 max_size, typename type_eq_t>
class circular_linked_list
{
public:
private:

};
} // Recluse
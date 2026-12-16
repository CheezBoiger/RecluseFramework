//
#pragma once

#include "Recluse/Types.hpp"
#include <Recluse/Memory/Allocator.hpp>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace Recluse {


template<typename _Key, typename _Value, typename _Hash, typename _Comparer, typename _CompareEqual, typename _Allocator>
class hash_table
{
private:

    struct KeyValuePair
    {
        _Key    _key;
        _Value  _value;
    };

public:

    hash_table() { }

private:
    _Comparer       _comparer;
    _CompareEqual   _equal;
    _Allocator      _allocator;
    _Hash           _hasher;
    KeyValuePair*   _table;
    U32             _entriesCount;
    U32             _totalEntriesCount;
};

// Fixed unordered map is a cache friendly map structure that uses open addressing for collisions.
// Copy construction uses a copy of the allocator state (or the same allocator when storage is a reference);
// allocator copies must be able to free allocations they create.
// This is best used for small data storage and caching, not intended for scaling.
template<typename _key, typename _value, size_t fixed_size = 128, bool resizable = false, typename _hash = std::hash<_key>,
    typename _allocator = allocator_t<malloc_strategy_t>, typename allocator_storage = _allocator>
class fixed_unordered_map
{
public:
    typedef _value& value_reference;
    typedef const _value& const_value_reference;
    typedef _value* value_pointer;
    typedef const _value* const_value_pointer;
    typedef _key& key_reference;

    struct _key_value_pair
    {
        _key key;
        _value value;
        Bool isUsed;

        _key_value_pair(const _key& key, const _value& value)
            : key(key), value(value), isUsed(true) { }

        _key_value_pair(_key&& key, _value&& value)
            : key(std::move(key)), value(std::move(value)), isUsed(true) { }
    };

private:
    struct slot_type
    {
        typename std::aligned_storage<sizeof(_key_value_pair), alignof(_key_value_pair)>::type storage;
        bool engaged;

        slot_type() : engaged(false) { }
        slot_type(const slot_type&) = delete;
        slot_type& operator=(const slot_type&) = delete;
        ~slot_type() { reset(); }

        explicit operator bool() const { return engaged; }
        _key_value_pair* operator->() { return reinterpret_cast<_key_value_pair*>(&storage); }
        const _key_value_pair* operator->() const { return reinterpret_cast<const _key_value_pair*>(&storage); }

        void emplace(const _key& key, const _value& value) {
            new (&storage) _key_value_pair(key, value);
            engaged = true;
        }

        void emplace(_key&& key, _value&& value) {
            new (&storage) _key_value_pair(std::move(key), std::move(value));
            engaged = true;
        }

        void reset() {
            if (engaged) {
                operator->()->~_key_value_pair();
                engaged = false;
            }
        }
    };

public:
    template<bool IsConst>
    struct basic_iterator
    {
    private:
        typedef typename std::conditional<IsConst, const fixed_unordered_map, fixed_unordered_map>::type map_type;
        typedef typename std::conditional<IsConst, const_value_reference, value_reference>::type reference_type;
        typedef typename std::conditional<IsConst, const_value_pointer, value_pointer>::type pointer_type;

        map_type* storage;
        size_t index;

        void skip_if_invalid() {
            if (!storage) return;
            while (index < storage->max_size && !storage->container[index])
                ++index;
        }

        template<bool>
        friend struct basic_iterator;

    public:
        basic_iterator(map_type* storage, size_t index)
            : storage(storage), index(index) { skip_if_invalid(); }

        reference_type operator*() const { return storage->container[index]->value; }
        pointer_type operator->() const { return &storage->container[index]->value; }

        template<bool OtherConst>
        bool operator==(const basic_iterator<OtherConst>& other) const {
            return storage == other.storage && index == other.index;
        }

        template<bool OtherConst>
        bool operator!=(const basic_iterator<OtherConst>& other) const {
            return !(*this == other);
        }

        basic_iterator operator++(int) {
            basic_iterator temp = *this;
            ++(*this);
            return temp;
        }

        basic_iterator& operator++() {
            ++index;
            skip_if_invalid();
            return *this;
        }
    };

    typedef basic_iterator<false> iterator;
    typedef basic_iterator<true> const_iterator;

    fixed_unordered_map(_allocator& allocator = _allocator(), size_t new_size = fixed_size)
        : container(nullptr), m_entrysCount(0), max_size(new_size), allocator(allocator) {
        container = allocate_storage(max_size);
    }

    fixed_unordered_map(const fixed_unordered_map& map)
        : _hasher(map._hasher)
        , container(nullptr)
        , m_entrysCount(0)
        , max_size(map.max_size)
        , allocator(map.allocator) {
        container = clone_storage(map.container, max_size, m_entrysCount);
    }

    fixed_unordered_map& operator=(const fixed_unordered_map& map) {
        if (this == &map) {
            return *this;
        }

        size_t new_entry_count = 0;
        slot_type* new_container = clone_storage(map.container, map.max_size, new_entry_count);
        try {
            _hasher = map._hasher;
        } catch (...) {
            destroy_storage(new_container, map.max_size);
            throw;
        }

        destroy_storage(container, max_size);
        container = new_container;
        max_size = map.max_size;
        m_entrysCount = new_entry_count;
        return *this;
    }

    fixed_unordered_map(fixed_unordered_map&& map)
        : _hasher(std::move(map._hasher))
        , container(nullptr)
        , m_entrysCount(0)
        , max_size(map.max_size)
        , allocator(std::move(map.allocator)) {
        container = allocate_storage(max_size);
        try {
            for (size_t i = 0; i < max_size; ++i) {
                if (map.container[i]) {
                    container[i].emplace(std::move(map.container[i]->key), std::move(map.container[i]->value));
                    ++m_entrysCount;
                }
            }
        } catch (...) {
            destroy_storage(container, max_size);
            container = nullptr;
            throw;
        }
        map.clear();
    }

    fixed_unordered_map& operator=(fixed_unordered_map&& map) {
        if (this == &map) {
            return *this;
        }

        slot_type* new_container = allocate_storage(map.max_size);
        size_t new_entry_count = 0;
        try {
            for (size_t i = 0; i < map.max_size; ++i) {
                if (map.container[i]) {
                    new_container[i].emplace(std::move(map.container[i]->key), std::move(map.container[i]->value));
                    ++new_entry_count;
                }
            }
            _hasher = std::move(map._hasher);
        } catch (...) {
            destroy_storage(new_container, map.max_size);
            throw;
        }

        destroy_storage(container, max_size);
        container = new_container;
        max_size = map.max_size;
        m_entrysCount = new_entry_count;
        map.clear();
        return *this;
    }

    ~fixed_unordered_map() {
        destroy_storage(container, max_size);
    }

    value_reference operator[](const _key& key) {
        iterator it = find(key);
        if (it != end()) {
            return *it;
        }

        it = insert_helper(key, _value{});
        if (it == end()) {
            if constexpr (resizable) {
                resize_table(next_capacity());
                it = insert_helper(key, _value{});
            } else {
                throw std::length_error("fixed_unordered_map is full");
            }
        }
        return *it;
    }

    const_value_reference operator[](const _key& key) const {
        const_iterator it = find(key);
        if (it == end()) {
            throw std::out_of_range("fixed_unordered_map key not found");
        }
        return *it;
    }

    iterator insert(const _key& key, const _value& value) {
        iterator it = insert_helper(key, value);
        if (it == end()) {
            if constexpr (resizable) {
                _value value_copy(value);
                resize_table(next_capacity());
                it = insert_helper(key, value_copy);
            }
        }
        return it;
    }

    iterator find(const _key& key) {
        if (max_size == 0) return end();
        size_t start_idx = _hasher(key) % max_size;
        size_t index = start_idx;
        do {
            if (container[index] && container[index]->key == key) {
                return iterator(this, index);
            }
            index = (index + 1) % max_size;
        } while (index != start_idx);
        return end();
    }

    const_iterator find(const _key& key) const {
        if (max_size == 0) return end();
        size_t start_idx = _hasher(key) % max_size;
        size_t index = start_idx;
        do {
            if (container[index] && container[index]->key == key) {
                return const_iterator(this, index);
            }
            index = (index + 1) % max_size;
        } while (index != start_idx);
        return end();
    }

    iterator begin() { return iterator(this, 0); }
    iterator end() { return iterator(this, max_size); }
    const_iterator begin() const { return const_iterator(this, 0); }
    const_iterator end() const { return const_iterator(this, max_size); }

    void clear() {
        for (size_t i = 0; i < max_size; ++i) {
            container[i].reset();
        }
        m_entrysCount = 0;
    }

    size_t size() const { return m_entrysCount; }
    size_t capacity() const { return max_size; }
    bool empty() const { return m_entrysCount == 0; }
    
private:
    slot_type* allocate_storage(size_t capacity) {
        if (capacity == 0) return nullptr;
        if (capacity > static_cast<size_t>(-1) / sizeof(slot_type)) {
            throw std::length_error("fixed_unordered_map allocation size overflow");
        }

        void* memory = allocator.allocate(sizeof(slot_type) * capacity, static_cast<U16>(alignof(slot_type)));
        if (!memory) throw std::bad_alloc();

        slot_type* slots = static_cast<slot_type*>(memory);
        size_t constructed = 0;
        try {
            for (; constructed < capacity; ++constructed) {
                new (&slots[constructed]) slot_type();
            }
        } catch (...) {
            while (constructed > 0) {
                slots[--constructed].~slot_type();
            }
            allocator.free(slots);
            throw;
        }
        return slots;
    }

    void destroy_storage(slot_type* slots, size_t capacity) {
        if (!slots) return;
        for (size_t i = 0; i < capacity; ++i) {
            slots[i].~slot_type();
        }
        allocator.free(slots);
    }

    slot_type* clone_storage(const slot_type* source, size_t capacity, size_t& entry_count) {
        slot_type* slots = allocate_storage(capacity);
        entry_count = 0;
        try {
            for (size_t i = 0; i < capacity; ++i) {
                if (source[i]) {
                    slots[i].emplace(source[i]->key, source[i]->value);
                    ++entry_count;
                }
            }
        } catch (...) {
            destroy_storage(slots, capacity);
            throw;
        }
        return slots;
    }

    size_t next_capacity() const {
        if (max_size == 0) return 1;
        if (max_size > static_cast<size_t>(-1) / 2) {
            throw std::length_error("fixed_unordered_map capacity overflow");
        }
        return max_size * 2;
    }

    iterator insert_helper(const _key& key, const _value& value) {
        if (max_size == 0) return end();
        size_t start_index = _hasher(key) % max_size;
        size_t index = start_index;
        do {
            if (!container[index]) {
                container[index].emplace(key, value);
                ++m_entrysCount;
                return iterator(this, index);
            }
            if (container[index]->key == key) {
                container[index]->value = value;
                return iterator(this, index);
            }
            index = (index + 1) % max_size;
        } while (index != start_index);
        return end();
    }

    void resize_table(size_t new_size) {
        slot_type* new_container = allocate_storage(new_size);
        size_t new_entry_count = 0;
        try {
            for (size_t i = 0; i < max_size; ++i) {
                if (!container[i]) continue;
                const _key& key = container[i]->key;
                const _value& value = container[i]->value;
                size_t index = _hasher(key) % new_size;
                while (new_container[index]) {
                    index = (index + 1) % new_size;
                }
                new_container[index].emplace(key, value);
                ++new_entry_count;
            }
        } catch (...) {
            destroy_storage(new_container, new_size);
            throw;
        }

        destroy_storage(container, max_size);
        container = new_container;
        max_size = new_size;
        m_entrysCount = new_entry_count;
    }

    _hash _hasher;
    slot_type* container;
    size_t m_entrysCount;
    size_t max_size;
    allocator_storage allocator;
}; 
} // Recluse
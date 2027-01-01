//
#include <Recluse/Memory/LinearAllocationStrategy.hpp>
#pragma once

namespace Recluse {


template<typename type_t, size_t max_count>
class array
{
public:
    struct iterator {
        size_t idx;
        iterator(size_t idx) { }
        type_t& operator*() { return  }
    };
    array()
    {
    }

    ~array()
    {
    }

    type_t& operator[](size_t index) { return data[index]; }
    const type_t& operator[](size_t index) const { return data[index]; }

    type_t& at(size_t idx) const { return data[idx % max_count]; }
    size_t size() const { return max_count; }

private:
    type_t data[max_count];
};
} // Recluse
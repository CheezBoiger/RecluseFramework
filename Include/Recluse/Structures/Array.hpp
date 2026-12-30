//
#include <Recluse/Memory/LinearAllocationStrategy.hpp>
#pragma once

namespace Recluse {


template<typename type_t, size_t max_count>
class array
{
public:
    array()
    {
    }

    ~array()
    {
    }

    type_t& operator[](size_t index) { return data[index]; }
    const type_t& operator[](size_t index) const { return data[index]; }

private:
    type_t data[max_count];
};
} // Recluse
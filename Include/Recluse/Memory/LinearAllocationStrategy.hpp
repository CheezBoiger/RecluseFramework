//
#pragma once

#include <Recluse/Memory/Allocator.hpp>
#include <Recluse/Memory/MemoryCommon.hpp>
#include <Recluse/Math/MathCommons.hpp>

#include <Recluse/Messaging.hpp>

namespace Recluse {


// Stack allocator, or linear allocator, which handles 
// temporary data to be used briefly.
class RecluseFramework_PUBLIC_API LinearStrategy
{
public:
    LinearStrategy()
        : m_top(0ull) { }

    ResultCode on_initialize(allocator_t<LinearStrategy>* super)
    {
        m_top = super->get_base_address();
        return RecluseResult_Ok;
    }

    ResultCode on_allocate(allocator_t<LinearStrategy>* super, allocation_t* pOutput, U64 requestSz, U16 alignment)
    {
        R_ASSERT(Math::isPowerOf2(alignment));
        const UPtr endAddr      = super->get_base_address() + super->get_total_size_bytes();
        const UPtr alignedAddr  = align(m_top, alignment);

        if (alignedAddr > endAddr || requestSz > endAddr - alignedAddr) 
        {
            return RecluseResult_OutOfMemory;
        }

        pOutput->baseAddress        = alignedAddr;
        pOutput->sizeBytes          = requestSz + (alignedAddr - m_top);
        m_top                       = alignedAddr + requestSz;

        return RecluseResult_Ok;
    }

    UPtr getTop() const 
    {
        return m_top;
    }

    ResultCode on_reset(allocator_t<LinearStrategy>* super)
    { 
        m_top = super->get_base_address();
        return RecluseResult_Ok;
    }

    ResultCode on_clean_up(allocator_t<LinearStrategy>* super)
    {   
        // Nothing to clean
        return RecluseResult_Ok;
    }

    ResultCode on_free(allocator_t<LinearStrategy>* super, allocation_t* pOutput)
    {
        return RecluseResult_NoImpl;
    }

    ResultCode on_rebase(allocator_t<LinearStrategy>* super, UPtr newAddress, U64 sizeBytes)
    {
        // super still holds the original base address, so get the offset of it.
        UPtr offset = m_top - super->get_base_address();

        // Should be the minimum between these two, especially if the new size is now smaller.
        offset = Math::minimum((U64)offset, sizeBytes);

        m_top = newAddress + offset;
        return RecluseResult_Ok;
    }

private:
    UPtr m_top;
};

typedef allocator_t<LinearStrategy> LinearAllocator;
} // Recluse
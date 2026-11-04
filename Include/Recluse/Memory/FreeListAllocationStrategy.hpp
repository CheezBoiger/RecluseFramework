//
#pragma once

#include "Recluse/Memory/Allocator.hpp"
#include "Recluse/Memory/MemoryCommon.hpp"

#include <list>

namespace Recluse {


class FreeListStrategy
{
private:

    struct MemBlock 
    {
        U64         addressOffsetBytes;
        U64         blockSizeBytes;
    };

public:

    FreeListStrategy()
        : m_memBlockStart(nullptr) { }

    ~FreeListStrategy() 
    {
        m_memBlocks.clear();
    }

    ResultCode on_initialize(allocator_t<FreeListStrategy>* super);
    ResultCode on_allocate(allocator_t<FreeListStrategy>* super, allocation_t* pOutput, U64 requestSz, U16 alignment);
    ResultCode on_free(allocator_t<FreeListStrategy>* super, allocation_t* pOutput);
    
    ResultCode on_reset(allocator_t<FreeListStrategy>* super);
    ResultCode on_clean_up(allocator_t<FreeListStrategy>* super);

    ResultCode on_rebase(allocator_t<FreeListStrategy>* super, UPtr newAddress, U64 sizeBytes)
    {
        return RecluseResult_NoImpl;
    }

private:
    
    MemBlock*           m_memBlockStart;
    std::list<MemBlock> m_memBlocks;
};
} // Recluse
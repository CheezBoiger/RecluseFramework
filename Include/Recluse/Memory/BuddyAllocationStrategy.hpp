//
#pragma once

#include <Recluse/Types.hpp>

#include <Recluse/Memory/Allocator.hpp>

#include <vector>
#include <map>
#include <set>

namespace Recluse {


// Buddy allocator strategy implementation. The managed size must be a power of two.
// Blocks are naturally aligned to their size, relative to the allocator base address.
//
class BuddyStrategy
{
public:

    typedef allocation_t BlockAllocation;

    RecluseFramework_PUBLIC_API BuddyStrategy()
        : m_maxOrder(0) 
        , m_totalSizeBytes(0ull)
    { }

    RecluseFramework_PUBLIC_API ResultCode on_initialize(allocator_t<BuddyStrategy>* super);
    RecluseFramework_PUBLIC_API ResultCode on_allocate(allocator_t<BuddyStrategy>* super, allocation_t* pOutput, U64 requestSz, U16 alignment);
    RecluseFramework_PUBLIC_API ResultCode on_free(allocator_t<BuddyStrategy>* super, allocation_t* pOutput);
    RecluseFramework_PUBLIC_API ResultCode on_reset(allocator_t<BuddyStrategy>* super);
    RecluseFramework_PUBLIC_API ResultCode on_clean_up(allocator_t<BuddyStrategy>* super);

    ResultCode on_rebase(allocator_t<BuddyStrategy>* super, UPtr newAddress, U64 sizeBytes)
    {
        return RecluseResult_NoImpl;
    }

    private:

        struct Block
        {
            U64 offsetBytes;
            U32 order;
        };

        std::vector<std::set<U64>>                  m_freeList;         // Free block offsets, indexed by order.
        std::map<UPtr, Block>                       m_allocatedBlocks;  // Keyed by the returned (aligned) address.
        U32                                         m_maxOrder;
        U64                                         m_totalSizeBytes;
    };

typedef allocator_t<BuddyStrategy> BuddyAllocator;
} // Recluse
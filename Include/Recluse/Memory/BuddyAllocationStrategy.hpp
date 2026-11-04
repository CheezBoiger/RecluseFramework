//
#pragma once

#include <Recluse/Types.hpp>

#include <Recluse/Memory/Allocator.hpp>

#include <vector>
#include <map>

namespace Recluse {


struct BuddyBlock 
{
    U64     memSzBytes;     // Likely sizes of 64 KB
    U64     addressBytes;    // Offset of the buddy block in virtual memory.
    U64     blockId;        // block id.
};

// Buddy allocator strategy implementation.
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

    inline BlockAllocation makeBlockAllocation(U64 blockAddress, U64 blockSzBytes)
    {
        return { blockAddress, blockSzBytes };
    }

private:

    std::vector<std::vector<BuddyBlock>>        m_freeList;
    std::map<SizeT, BlockAllocation>            m_allocatedBlocks;
    U32                                         m_maxOrder;
    size_t                                      m_totalSizeBytes;
};

typedef allocator_t<BuddyStrategy> BuddyAllocator;
} // Recluse
//
#include <Recluse/Memory/BuddyAllocationStrategy.hpp>
#include <Recluse/Memory/MemoryCommon.hpp>
#include <Recluse/Math/MathCommons.hpp>
#include <Recluse/Messaging.hpp>

namespace Recluse {
namespace {

// Smallest order such that (1 << order) >= sizeBytes.
U32 orderOf(U64 sizeBytes)
{
    U32 order = 0;
    while (order < 63 && (1ull << order) < sizeBytes)
        ++order;
    return order;
}
} // namespace


ResultCode BuddyStrategy::on_initialize(allocator_t<BuddyStrategy>* super)
{
    const U64 totalSzBytes = super->get_total_size_bytes();

    // Size must be power of 2.
    if (!Math::isPowerOf2(totalSzBytes))
        return RecluseResult_InvalidArgs;

    m_totalSizeBytes    = totalSzBytes;
    m_maxOrder          = orderOf(totalSzBytes);

    return on_reset(super);
}


ResultCode BuddyStrategy::on_allocate(allocator_t<BuddyStrategy>* super, allocation_t* pOutput, U64 requestSz, U16 alignment)
{
    if (!pOutput || !Math::isPowerOf2(alignment))
        return RecluseResult_InvalidArgs;

    const UPtr baseAddr = super->get_base_address();
    // Blocks are only naturally aligned if the base address is too, otherwise pad the request.
    const U64 padding   = alignOffset(baseAddr, alignment) ? alignment - 1ull : 0ull;
    if (requestSz > m_totalSizeBytes || padding > m_totalSizeBytes - requestSz)
        return RecluseResult_OutOfMemory;

    U64 neededSzBytes = requestSz + padding;
    if (neededSzBytes < alignment)
        neededSzBytes = alignment;
    if (neededSzBytes > m_totalSizeBytes)
        return RecluseResult_OutOfMemory;

    const U32 order = orderOf(neededSzBytes);
    U32 splitOrder  = order;
    while (splitOrder <= m_maxOrder && m_freeList[splitOrder].empty())
        ++splitOrder;

    if (splitOrder > m_maxOrder)
        return RecluseResult_OutOfMemory;

    const U64 offset = *m_freeList[splitOrder].begin();
    m_freeList[splitOrder].erase(m_freeList[splitOrder].begin());

    // Split down to the requested order, releasing the upper half of each split.
    while (splitOrder > order)
    {
        --splitOrder;
        m_freeList[splitOrder].insert(offset + (1ull << splitOrder));
    }

    pOutput->baseAddress                        = align(baseAddr + offset, alignment);
    pOutput->sizeBytes                          = (1ull << order);
    m_allocatedBlocks[pOutput->baseAddress]     = { offset, order };

    return RecluseResult_Ok;
}


ResultCode BuddyStrategy::on_free(allocator_t<BuddyStrategy>* super, allocation_t* pOutput)
{
    auto it = m_allocatedBlocks.find(pOutput->baseAddress);
    if (it == m_allocatedBlocks.end()) 
        return RecluseResult_Failed;

    U64 offset  = it->second.offsetBytes;
    U32 order   = it->second.order;
    pOutput->sizeBytes = (1ull << order);
    m_allocatedBlocks.erase(it);

    // Merge with the buddy block for as long as it is also free.
    while (order < m_maxOrder)
    {
        auto buddy = m_freeList[order].find(offset ^ (1ull << order));
        if (buddy == m_freeList[order].end())
            break;
        m_freeList[order].erase(buddy);
        offset &= ~(1ull << order);
        ++order;
    }

    m_freeList[order].insert(offset);
    return RecluseResult_Ok;
}


ResultCode BuddyStrategy::on_reset(allocator_t<BuddyStrategy>* super)
{
    m_allocatedBlocks.clear();
    m_freeList.assign(m_maxOrder + 1, std::set<U64>());
    m_freeList[m_maxOrder].insert(0ull);
    return RecluseResult_Ok;
}


ResultCode BuddyStrategy::on_clean_up(allocator_t<BuddyStrategy>* super)
{
    // Wipe out everything.
    m_freeList.clear();
    m_allocatedBlocks.clear();

    return RecluseResult_Ok;
}
} // Recluse

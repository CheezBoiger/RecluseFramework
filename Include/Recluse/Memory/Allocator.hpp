// 
#ifndef RECLUSE_ALLOCATOR_HPP
#define RECLUSE_ALLOCATOR_HPP
#pragma once

#include <Recluse/Types.hpp>
#include <Recluse/Memory/MemoryCommon.hpp>
#include <Recluse/Messaging.hpp>

#include <RecluseFramework_exports.hpp>

#include <cstdlib>
#include <limits>
#include <utility>

namespace Recluse {

class MemoryPool;


//! Recluse allocation struct. Contains info of the suballocation for the requested data.
typedef struct allocation_t 
{
    UPtr    baseAddress;        //< Base address/ starting address of the allocated object.
    U64     sizeBytes;          //< The size of the allocated memory that represents this object.
} *allocation_ptr_t, &allocation_ref_t;

//! Recluse allocator that stores and dispatches to one compile-time strategy policy.
//! Use allocator_t<Strategy> for different policies; pass a Strategy value to the
//! constructor when a strategy needs per-instance configuration. Strategies must provide:
//!     on_initialize(allocator_t<strategy_t>* super)
//!     on_allocate(allocator_t<strategy_t>* super, allocation_t* output, U64 requestSizeBytes, U16 alignment)
//!     on_free(allocator_t<strategy_t>* super, allocation_t* input)
//!     on_reset(allocator_t<strategy_t>* super)
//!     on_rebase(allocator_t<strategy_t>* super, UPtr newAddress, U64 sizeBytes)
//!     on_clean_up(allocator_t<strategy_t>* super)
//! 
template<typename strategy_t>
class allocator_t
{
public:
    allocator_t(bool independent = false, UPtr basePtr = 0ull, U64 sizeBytes = 0ull)
        : m_totalSizeBytes(0ull)
        , m_pMemoryBaseAddr(0ull)
        , m_lastError(RecluseResult_Ok)
        , m_independentAllocation(independent)
        , m_strategy()
    {
        initialize(basePtr, sizeBytes);
    }

    explicit allocator_t(strategy_t strategy, bool independent = false, UPtr basePtr = 0ull, U64 sizeBytes = 0ull)
        : m_totalSizeBytes(0ull)
        , m_pMemoryBaseAddr(0ull)
        , m_lastError(RecluseResult_Ok)
        , m_independentAllocation(independent)
        , m_strategy(std::move(strategy))
    {
        initialize(basePtr, sizeBytes);
    }

    ~allocator_t() { cleanUp(); }

    allocator_t(const allocator_t&) = delete;
    allocator_t& operator=(const allocator_t&) = delete;

    allocator_t(allocator_t&& other)
        : m_totalSizeBytes(other.m_totalSizeBytes)
        , m_pMemoryBaseAddr(other.m_pMemoryBaseAddr)
        , m_lastError(other.m_lastError)
        , m_independentAllocation(other.m_independentAllocation)
        , m_strategy(std::move(other.m_strategy))
    {
        other.m_totalSizeBytes = 0ull;
        other.m_pMemoryBaseAddr = 0ull;
        other.m_independentAllocation = false;
        other.m_lastError = RecluseResult_Ok;
    }

    allocator_t& operator=(allocator_t&& other)
    {
        if (this != &other) {
            cleanUp();
            m_totalSizeBytes = other.m_totalSizeBytes;
            m_pMemoryBaseAddr = other.m_pMemoryBaseAddr;
            m_lastError = other.m_lastError;
            m_independentAllocation = other.m_independentAllocation;
            m_strategy = std::move(other.m_strategy);

            other.m_totalSizeBytes = 0ull;
            other.m_pMemoryBaseAddr = 0ull;
            other.m_independentAllocation = false;
            other.m_lastError = RecluseResult_Ok;
        }
        return *this;
    }

    //! Initialize an allocator over caller-provided memory or a privately owned buffer.
    void initialize(UPtr pBasePtr, U64 sizeBytes)
    {
        if (sizeBytes == 0) return;
        if (is_initialized()) {
            set_last_error(RecluseResult_AlreadyExists);
            return;
        }
        if (sizeBytes > static_cast<U64>(std::numeric_limits<size_t>::max())) {
            set_last_error(RecluseResult_OutOfMemory);
            return;
        }

        if (m_independentAllocation) {
            void* buffer = std::malloc(static_cast<size_t>(sizeBytes));
            if (!buffer) {
                set_last_error(RecluseResult_OutOfMemory);
                return;
            }
            pBasePtr = reinterpret_cast<UPtr>(buffer);
        }
        if (pBasePtr == 0ull) {
            set_last_error(RecluseResult_InvalidArgs);
            return;
        }

        m_totalSizeBytes = sizeBytes;
        m_pMemoryBaseAddr = pBasePtr;
        const ResultCode result = m_strategy.on_initialize(this);
        if (result != RecluseResult_Ok) {
            m_strategy.on_clean_up(this);
            if (m_independentAllocation) std::free(reinterpret_cast<void*>(m_pMemoryBaseAddr));
            m_totalSizeBytes = 0ull;
            m_pMemoryBaseAddr = 0ull;
        }
        set_last_error(result);
    }

    //! Request memory from the selected strategy.
    void* allocate(U64 requestSz, U16 alignment = 1)
    {
        allocation_t allocation = { };
        const ResultCode result = m_strategy.on_allocate(this, &allocation, requestSz, alignment);
        set_last_error(result);
        return result == RecluseResult_Ok ? reinterpret_cast<void*>(allocation.baseAddress) : nullptr;
    }

    void free(void* ptr)
    {
        if (!ptr) {
            set_last_error(RecluseResult_Ok);
            return;
        }
        allocation_t allocation = { };
        allocation.baseAddress = reinterpret_cast<UPtr>(ptr);
        allocation.sizeBytes = ~0ull;
        set_last_error(m_strategy.on_free(this, &allocation));
    }

    void reset()
    {
        set_last_error(m_strategy.on_reset(this));
    }

    void cleanUp()
    {
        ResultCode result = RecluseResult_Ok;
        if (is_initialized()) result = m_strategy.on_clean_up(this);
        if (m_independentAllocation && m_pMemoryBaseAddr != 0ull)
            std::free(reinterpret_cast<void*>(m_pMemoryBaseAddr));

        m_totalSizeBytes = 0ull;
        m_pMemoryBaseAddr = 0ull;
        m_independentAllocation = false;
        set_last_error(result);
    }

    ResultCode rebase(UPtr newAddress, U64 sizeBytes)
    {
        if (!is_initialized() || newAddress == 0ull || sizeBytes == 0ull) {
            set_last_error(RecluseResult_InvalidArgs);
            return get_last_error();
        }

        const ResultCode result = m_strategy.on_rebase(this, newAddress, sizeBytes);
        if (result == RecluseResult_Ok) {
            if (m_independentAllocation && newAddress != m_pMemoryBaseAddr)
                std::free(reinterpret_cast<void*>(m_pMemoryBaseAddr));
            m_independentAllocation = m_independentAllocation && newAddress == m_pMemoryBaseAddr;
            m_totalSizeBytes = sizeBytes;
            m_pMemoryBaseAddr = newAddress;
        }
        set_last_error(result);
        return result;
    }

    UPtr get_base_address() const { return m_pMemoryBaseAddr; }
    U64 get_total_size_bytes() const { return m_totalSizeBytes; }
    ResultCode get_last_error() const { return m_lastError; }
    bool is_initialized() const { return m_pMemoryBaseAddr != 0ull; }
    bool is_independent_alloc() const { return m_independentAllocation; }

private:
    void set_last_error(ResultCode err) { m_lastError = err; }

    U64 m_totalSizeBytes;
    UPtr m_pMemoryBaseAddr;
    ResultCode m_lastError;
    Bool m_independentAllocation;
    strategy_t m_strategy;
};


class malloc_strategy_t
{
public:
    ResultCode on_initialize(allocator_t<malloc_strategy_t>* super)
    {
        return RecluseResult_Ok;
    }

    ResultCode on_allocate(allocator_t<malloc_strategy_t>* super, allocation_t* pOutput, U64 requestSz, U16 alignment = 1)
    {
        if (!pOutput || alignment == 0 || (alignment & (alignment - 1)) != 0)
            return RecluseResult_InvalidArgs;

        const U64 effectiveAlignment = alignment < alignof(void*) ? alignof(void*) : alignment;
        const U64 overhead = effectiveAlignment - 1 + sizeof(void*);
        const U64 maxSize = static_cast<U64>(std::numeric_limits<size_t>::max());
        if (requestSz > maxSize - overhead)
            return RecluseResult_OutOfMemory;

        void* rawMemory = std::malloc(static_cast<size_t>(requestSz + overhead));
        if (!rawMemory)
            return RecluseResult_OutOfMemory;

        const UPtr start = reinterpret_cast<UPtr>(rawMemory) + sizeof(void*);
        const UPtr alignedAddress = (start + effectiveAlignment - 1) & ~static_cast<UPtr>(effectiveAlignment - 1);
        reinterpret_cast<void**>(alignedAddress)[-1] = rawMemory;
        pOutput->baseAddress = alignedAddress;
        pOutput->sizeBytes = requestSz;
        return RecluseResult_Ok;
    }

    ResultCode on_free(allocator_t<malloc_strategy_t>* super, allocation_t* pOutput)
    {
        if (!pOutput || pOutput->baseAddress == 0ull)
            return RecluseResult_InvalidArgs;
        std::free(reinterpret_cast<void**>(pOutput->baseAddress)[-1]);
        return RecluseResult_Ok;
    }

    ResultCode on_rebase(allocator_t<malloc_strategy_t>* super, UPtr newAddress, U64 sizeBytes) { return RecluseResult_Ok; }
    ResultCode on_reset(allocator_t<malloc_strategy_t>* super) { return RecluseResult_Ok; }
    ResultCode on_clean_up(allocator_t<malloc_strategy_t>* super) { return RecluseResult_Ok; }
};

typedef allocator_t<malloc_strategy_t> malloc_allocator_t;
} // Recluse


// Operator overload for placement new.
// This will allow us to overload the placement new operator in c++, to utilize our custom memory allocations.:
// ex. 
//          Object* pObj = new (allocator) Object();
//
template<typename strategy_t>
void*   operator new (size_t sizeBytes, Recluse::allocator_t<strategy_t>* alloc)
{
    R_ASSERT(alloc != NULL);
    return alloc->allocate(sizeBytes, static_cast<Recluse::u16>(Recluse::pointerSizeBytes()));
}

template<typename strategy_t>
void* operator new[] (size_t bytes, Recluse::allocator_t<strategy_t>* alloc)
{
    R_ASSERT(alloc != NULL);
    return alloc->allocate(bytes, static_cast<Recluse::u16>(Recluse::pointerSizeBytes()));
}

// Operator overload for deleting allocated pointers.
// This is a helpful function, instead of having to all individually the object allocator, and performing a bunch of
// stuff...
//
template<typename strategy_t>
void    operator delete (void* ptr, Recluse::allocator_t<strategy_t>* alloc)
{
    R_ASSERT(alloc != NULL);

    alloc->free(ptr);

    R_DEBUG_WRAP(Recluse::ResultCode err = alloc->get_last_error());
    R_DEBUG_WRAP(R_ASSERT(err == Recluse::RecluseResult_Ok));
}

template<typename strategy_t>
void    operator delete[] (void* ptr, Recluse::allocator_t<strategy_t>* alloc)
{
    alloc->free(ptr);
}
#endif // RECLUSE_ALLOCATOR_HPP
// 
#ifndef RECLUSE_ALLOCATOR_HPP
#define RECLUSE_ALLOCATOR_HPP
#pragma once

#include <Recluse/Types.hpp>
#include <Recluse/Memory/MemoryCommon.hpp>
#include <Recluse/Messaging.hpp>

#include <RecluseFramework_exports.hpp>

namespace Recluse {

class MemoryPool;


//! Recluse allocation struct. Contains info of the suballocation for the requested data.
typedef struct allocation_t 
{
    UPtr    baseAddress;        //< Base address/ starting address of the allocated object.
    U64     sizeBytes;          //< The size of the allocated memory that represents this object.
} *allocation_ptr_t, &allocation_ref_t;

//! Recluse Allocator class. This is the class that is used for defining multiple allocation
//! data structures using a provided strategy.
//! 
//! Required declarations and implementations for the strategy to work:
//! 
//!     on_initialize(allocator_t<strategy_t>* super)
//!     on_allocate(allocator_t<strategy_t>* super, Allocation* output, U64 requestSizeBytes, U16 alignment)
//!     on_free(allocator_t<strategy_t>* super, Allocation* input)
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
        , m_independentAllocation(independent)
        , m_pMemoryBaseAddr(0ull) { initialize(basePtr, sizeBytes); }

    ~allocator_t() {
        cleanUp();
    }

    allocator_t(const allocator_t& other)
        : m_totalSizeBytes(other.m_totalSizeBytes)
        , m_independentAllocation(other.m_independentAllocation)
        , m_pMemoryBaseAddr(0ull)
        , m_lastError(RecluseResult_Ok)
        , m_strategy(other.m_strategy) {
        initialize(0ull, other.m_totalSizeBytes);
    }

    allocator_t& operator=(const allocator_t& other) {
        if (this != &other) {
            m_totalSizeBytes = other.m_totalSizeBytes;
            m_independentAllocation = other.m_independentAllocation;
            m_strategy = other.m_strategy;
            initialize(0ull, other.m_totalSizeBytes);
        }
        return *this;
    }

    allocator_t& operator=(allocator_t&& other) {
        if (this != &other) {
            m_totalSizeBytes        = other.m_totalSizeBytes;
            m_pMemoryBaseAddr       = other.m_pMemoryBaseAddr;
            m_independentAllocation = other.m_independentAllocation;
            m_strategy              = std::move(other.m_strategy);

            other.m_pMemoryBaseAddr = 0ull;
            other.m_totalSizeBytes = 0ull;
            other.m_independentAllocation = false;
        }
        return *this;
    }

    allocator_t(allocator_t&& other)
        : m_totalSizeBytes(other.m_totalSizeBytes)
        , m_pMemoryBaseAddr(other.m_pMemoryBaseAddr)
        , m_independentAllocation(other.m_independentAllocation)
        , m_strategy(std::move(other.m_strategy)) {
        other.m_pMemoryBaseAddr = 0ull;
        other.m_totalSizeBytes = 0ull;
        other.m_independentAllocation = false;
    }

    //! Allocator mem size and page size (usually 4kb). 
    void initialize(UPtr pBasePtr, U64 sizeBytes) {
        if (sizeBytes == 0) return;

        if (is_independent_alloc()) pBasePtr = reinterpret_cast<UPtr>(malloc(sizeBytes));

        if (!is_initialized()) {
            m_totalSizeBytes    = sizeBytes;
            m_pMemoryBaseAddr   = pBasePtr;
            ResultCode result = m_strategy.on_initialize(this);
            set_last_error(result);
        }
    }

    //! Allocation requirements.
    void* allocate(U64 requestSz, U16 alignment = 1) {
        allocation_t allocation = { };
        ResultCode err = m_strategy.on_allocate(this, &allocation, requestSz, alignment);
        set_last_error(err);
        return (void*)allocation.baseAddress;
    }

    void free(void* ptr) {
        allocation_t alloc = { };
        alloc.baseAddress = (UPtr)ptr;
        alloc.sizeBytes = ~0;
        ResultCode err = m_strategy.on_free(this, &alloc);
        set_last_error(err);
    }


    // Reset the allocator. This is more colloquially known as Clear().
    void reset() {
        ResultCode result = m_strategy.on_reset(this);
        set_last_error(result);
    }

    void cleanUp() {
        ResultCode result = m_strategy.on_clean_up(this);

        if (is_independent_alloc()) free((void*)m_pMemoryBaseAddr);

        m_totalSizeBytes    = 0;
        m_pMemoryBaseAddr   = 0ull;
        m_independentAllocation = false;
        set_last_error(result);
    }

    ResultCode rebase(UPtr newAddress, U64 sizeBytes) {
        if (!is_initialized()) {
            set_last_error(RecluseResult_Failed);
            return get_last_error();
        }
        ResultCode result = m_strategy.on_rebase(this, newAddress, sizeBytes);
        if (result == RecluseResult_Ok) {
            // allocator is rebased.
            // Check if this allocator was independently alloc'ed. Should be destroyed before rebasing.
            if (is_independent_alloc()) { free((void*)m_pMemoryBaseAddr); m_independentAllocation = false; }
            m_totalSizeBytes = sizeBytes;
            m_pMemoryBaseAddr = newAddress;
        }
        set_last_error(result);
        return result;
    }

    UPtr get_base_address() const { return m_pMemoryBaseAddr; }
    U64 get_total_size_bytes() const { return m_totalSizeBytes; }
    ResultCode get_last_error() const { return m_lastError; }
    bool is_initialized() const { return (m_pMemoryBaseAddr != 0ull); }
    bool is_independent_alloc() const { return m_independentAllocation; }

private:
    // A readable last error function, it is not really needed unless you manually override the last error.
    void set_last_error(ResultCode err) { m_lastError = err; }
    U64     m_totalSizeBytes;
    UPtr    m_pMemoryBaseAddr;
    ResultCode m_lastError = RecluseResult_Ok;
    Bool    m_independentAllocation;
    
    strategy_t m_strategy;
};


class malloc_strategy_t
{
public:
    malloc_strategy_t() { }
    ~malloc_strategy_t() { }

    ResultCode on_initialize(allocator_t<malloc_strategy_t>* super) { 
        return RecluseResult_Ok; 
    }

    ResultCode on_allocate(allocator_t<malloc_strategy_t>* super, allocation_t* pOutput, U64 requestSz, U16 alignment = 1) {
        U64 offset = alignment - 1 + sizeof(void*);
        U64 neededSzBytes = requestSz + offset;
        void* ptr = malloc(neededSzBytes);
        void** ptrr = (void**)(((UPtr)(ptr) + offset) & ~(alignment - 1));
        ptrr[-1] = ptr;
        pOutput->baseAddress = (U64)(void*)ptrr;
        pOutput->sizeBytes = requestSz;
        return RecluseResult_Ok;
    }

    ResultCode on_free(allocator_t<malloc_strategy_t>* super, allocation_t* pOutput) {
        void** ptrr = (void**)pOutput->baseAddress;
        ::free(ptrr[-1]);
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
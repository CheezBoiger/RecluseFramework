//
#pragma once

#include <Recluse/Memory/LinearAllocationStrategy.hpp>
#include <Recluse/Memory/MemoryPool.hpp>


namespace Recluse {


// Quick arena memory allocator, uses the linear allocation strategy to 
// suballocate quick blocks for user compute.
// defaultSizeBytes is the current max size of the memory heap to allocate from.
// dynamic is whether the memory heap can resize, or reallocate more memory if out. This invalidates previous pointers if 
// dynamic is true. If dynamic is false, then the memory heap will not reallocate more memory and will return nullptr if out of memory.
// pageSz is the page size, for paged memory heap allocations. Usually, should be 0, unless a massive heap is needed.
template<U32 defaultSizeBytes, Bool dynamic = false, U32 pageSz = 0ull>
class arena_allocator
{
public:
    
    arena_allocator(uint sizeBytes = defaultSizeBytes, uint pageSize = pageSz)
    {
        initialize(sizeBytes, pageSize);
    }

    ~arena_allocator()
    {
        destroy();
    }

    // Allocate and cast to Type. 
    // \param arrayCount The number of Type objects to allocate as an array. 1 is default. Should not be 0.
    template<typename Type>
    Type* allocate_type(U32 arrayCount = 1u, U16 alignment = 1u)
    {
        R_ASSERT_FORMAT(arrayCount > 0, "Incorrect size passed to allocate.");
        if (arrayCount == 0) return nullptr;
        Type* ptr = (Type*)allocator->allocate(sizeof(Type) * arrayCount, alignment);
        if constexpr (dynamic)
        {
            while (allocator->get_last_error() == RecluseResult_OutOfMemory)
            {
                // Resize with double to original, plus the requested size.
                Bool success = resize(static_cast<uint>(memory_pool.getTotalSizeBytes() * 2 + sizeof(Type)) * arrayCount, static_cast<uint>(memory_pool.getPageSizeBytes()));
                if (success)
                    ptr = (Type*)allocator->allocate(sizeof(Type) * arrayCount, alignment);
            }
        }
        return ptr;
    }

    void* allocate(UPtr sizeBytes, U16 alignment = 1u)
    {
        R_ASSERT(alignment > 0 && sizeBytes > 0);
        void* ptr = (void*)allocator->allocate(sizeBytes, alignment);
        if constexpr (dynamic)
        {
            while (allocator->get_last_error() == RecluseResult_OutOfMemory)
            {
                // Resize with double to original, plus the requested size.
                Bool success = resize(static_cast<uint>(memory_pool.getTotalSizeBytes() * 2 + sizeBytes), static_cast<uint>(memory_pool.getPageSizeBytes()));
                if (success)
                    ptr = (void*)allocator->allocate(sizeBytes, alignment);
            }
        }
        return ptr;
    }

    void free(void* ptr)
    {
        allocator->free(ptr);
    }

    void clear()
    {
        allocator->reset();
    }

    U32 get_total_allocations() const 
    {
        return 0;
    }

    UPtr get_base_address() const
    {
        return memory_pool.getBaseAddress() + sizeof(LinearAllocator);
    }

    Bool resize(uint newSize, uint pageSize)
    {
        memory_pool.resize(newSize, pageSize);
        allocator = (LinearAllocator*)memory_pool.getBaseAddress();
        ResultCode result = allocator->rebase(memory_pool.getPtrAddressAt(sizeof(LinearAllocator)), memory_pool.getTotalSizeBytes() - sizeof(LinearAllocator));
        return (result == RecluseResult_Ok);
    }

private:

    void initialize(u64 newSizeBytes, u64 pageSize)
    {
        memory_pool.preAllocate(newSizeBytes + sizeof(LinearAllocator), pageSize);
        allocator = new ((void*)memory_pool.getBaseAddress()) LinearAllocator();
        allocator->initialize(memory_pool.getPtrAddressAt(sizeof(LinearAllocator)), memory_pool.getTotalSizeBytes() - sizeof(LinearAllocator));
    }

    void destroy()
    {
        allocator->cleanUp();
        memory_pool.clear();
        memory_pool.release();
    }

    MemoryPool memory_pool;
    LinearAllocator* allocator;
};

// Memory arena is a scratch memory allocator that uses a linear allocation strategy to suballocate quick 
// blocks for user compute. It is designed for fast allocation and deallocation of memory, making it suitable 
// for temporary data structures and buffers that are frequently created and destroyed. 
// The MemoryArena class provides methods to allocate memory for specific types, allocate raw memory, 
// free allocated memory, clear the arena, and get the base address of the allocated memory. 
// It also supports dynamic resizing if needed.
class memory_arena
{
public:
    memory_arena(uint sizeBytes = 1024, uint pageSize = 0)
        : scratch_memory(sizeBytes, pageSize)
    {}

        // Allocate and cast to Type. 
    // \param arrayCount The number of Type objects to allocate as an array. 1 is default. Should not be 0.
    template<typename Type>
    Type* allocate_type(U32 arrayCount = 1u, U16 alignment = 1u)
    {
        R_ASSERT_FORMAT(arrayCount > 0, "Incorrect size passed to allocate.");
        if (arrayCount == 0) return nullptr;
        Type* ptr = (Type*)scratch_memory.allocate(sizeof(Type) * arrayCount, alignment);
        return ptr;
    }

    void* allocate(UPtr sizeBytes, U16 alignment = 1u)
    {
        R_ASSERT(alignment > 0 && sizeBytes > 0);
        void* ptr = (void*)scratch_memory.allocate(sizeBytes, alignment);
        return ptr;
    }

    void free(void* ptr)
    {
        scratch_memory.free(ptr);
    }

    void clear()
    {
        scratch_memory.clear();
    }

    void reset() {
        clear();
    }

    U32 get_total_allocations() const 
    {
        return 0;
    }

    UPtr get_base_address() const
    {
        return scratch_memory.get_base_address();
    }

private:
    arena_allocator<1024, false, 0> scratch_memory;
};
} // Recluse
//
#include <gtest/gtest.h>
#include <Recluse/Memory/MemoryArena.hpp>
#include <Recluse/Structures/LinkedList.hpp>
#include <Recluse/Memory/BuddyAllocationStrategy.hpp>
#include <Recluse/Memory/LinearAllocationStrategy.hpp>
#include <cstdlib>
#include <vector>

TEST(MemoryTest, MemoryArenaStaticAllocate)
{
    using namespace Recluse;
    arena_allocator<1024> memoryArena;
    const int varTest = 42;

    const float floatTest = 5.234f;
    struct TestStruct { int v; char f; };

    struct TestStruct* mo = memoryArena.allocate_type<struct TestStruct>();
    int* t0 = memoryArena.allocate_type<int>();

    *t0 = varTest;

    float* t1 = memoryArena.allocate_type<float>();

    *t1 = floatTest;

    struct TestStruct* t2 = memoryArena.allocate_type<struct TestStruct>(2);

    EXPECT_EQ(varTest, *t0);
    EXPECT_EQ(floatTest, *t1);
}

TEST(MemoryTest, MemoryArenaDynamic)
{
    using namespace Recluse;
    // Simple scratch memory, re-sizes to 32 byte allocations.
    arena_allocator<8, true> alloc;

    U64* c0 = alloc.allocate_type<U64>();
    ASSERT_NE(c0, nullptr);
    *c0 = 42;
    U64* c1 = alloc.allocate_type<U64>();
    ASSERT_NE(c1, nullptr);
    *c1 = 35;
    U64* c2 = alloc.allocate_type<U64>();
    ASSERT_NE(c2, nullptr);
    *c2 = 900;
    U64* c3 = alloc.allocate_type<U64>();
    ASSERT_NE(c3, nullptr);
    *c3 = 1030;

    U64* address = (U64*)alloc.get_base_address();

    EXPECT_EQ(42, address[0]);
    EXPECT_EQ(35, address[1]);
    EXPECT_EQ(900, address[2]);
    EXPECT_EQ(1030, address[3]);
}

TEST(MemoryTest, MemoryArenaDynamicHuge)
{
    using namespace Recluse;
    arena_allocator<8, true> alloc;

    for (u32 i = 0; i < 10000; ++i)
    {
        U64* ptr = alloc.allocate_type<U64>();
        ASSERT_NE(ptr, nullptr);
        *ptr = i;
    }

    U64* array = (U64*)alloc.get_base_address();
    for (u32 i = 0; i < 10000; ++i)
    {
        EXPECT_EQ(array[i], i);
    }
}

TEST(MemoryTest, MemoryArenaDynamicPaged)
{
    using namespace Recluse;
    // Simple scratch memory, re-sizes to 32 byte allocations. Paged to 4096
    arena_allocator<8, true, 4096ull> alloc;

    U64* c0 = alloc.allocate_type<U64>();
    *c0 = 42;
    U64* c1 = alloc.allocate_type<U64>();
    *c1 = 35;
    U64* c2 = alloc.allocate_type<U64>();
    *c2 = 900;
    U64* c3 = alloc.allocate_type<U64>();
    *c3 = 1030;

    U64* address = (U64*)alloc.get_base_address();

    EXPECT_EQ(42, address[0]);
    EXPECT_EQ(35, address[1]);
    EXPECT_EQ(900, address[2]);
    EXPECT_EQ(1030, address[3]);
}

TEST(MemoryTest, MemoryPoolClearDefault)
{
    using namespace Recluse;
    char data[10] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
    {
        MemoryPool arena((void*)data, 10 * sizeof(char));
        arena.clear(0xF);
    }

    EXPECT_EQ(data[0], 0xF);
    EXPECT_EQ(data[1], 0xF);

    {
        MemoryPool arena((void*)data, 10 * sizeof(char));
        char* ptr = (char*)arena.getBaseAddress();
        *ptr = 1;
    }

    EXPECT_EQ(data[0], 1);
    EXPECT_EQ(data[9], 0xF);
}

TEST(MemoryTest, BuddyAllocatorCoalescesAndReusesBlocks)
{
    using namespace Recluse;
    const UPtr base = 1ull << 20;
    BuddyAllocator allocator(false, base, 1024);

    std::vector<void*> blocks;
    for (u32 i = 0; i < 8; ++i)
    {
        void* block = allocator.allocate(100);
        ASSERT_NE(block, nullptr);
        for (void* other : blocks)
            EXPECT_GE(std::abs(static_cast<char*>(block) - static_cast<char*>(other)), 128);
        blocks.push_back(block);
    }
    EXPECT_EQ(allocator.allocate(1), nullptr);
    EXPECT_EQ(allocator.get_last_error(), RecluseResult_OutOfMemory);

    for (u32 i : { 1u, 6u, 3u, 4u, 0u, 7u, 2u, 5u })
    {
        allocator.free(blocks[i]);
        EXPECT_EQ(allocator.get_last_error(), RecluseResult_Ok);
    }
    void* whole = allocator.allocate(1024);
    EXPECT_EQ(reinterpret_cast<UPtr>(whole), base);
    allocator.free(whole);
    allocator.free(whole);
    EXPECT_EQ(allocator.get_last_error(), RecluseResult_Failed);
}

TEST(MemoryTest, BuddyAllocatorHonorsAlignmentAndBounds)
{
    using namespace Recluse;
    BuddyAllocator allocator(false, 1ull << 20, 4096);
    ASSERT_NE(allocator.allocate(1), nullptr);
    void* aligned = allocator.allocate(16, 1024);
    ASSERT_NE(aligned, nullptr);
    EXPECT_EQ(reinterpret_cast<UPtr>(aligned) % 1024, 0u);
    EXPECT_EQ(allocator.allocate(8192), nullptr);
    EXPECT_EQ(allocator.allocate(~0ull), nullptr);
    allocator.reset();
    EXPECT_NE(allocator.allocate(4096), nullptr);

    BuddyAllocator offsetBase(false, 100, 1024);
    void* padded = offsetBase.allocate(16, 64);
    ASSERT_NE(padded, nullptr);
    EXPECT_EQ(reinterpret_cast<UPtr>(padded) % 64, 0u);
    EXPECT_GE(reinterpret_cast<UPtr>(padded), 100u);
}

TEST(MemoryTest, LinearAllocatorAlignsAndResets)
{
    using namespace Recluse;
    const UPtr base = 4096;
    LinearAllocator allocator(false, base, 256);
    EXPECT_EQ(reinterpret_cast<UPtr>(allocator.allocate(3)), base);
    EXPECT_EQ(reinterpret_cast<UPtr>(allocator.allocate(8, 64)), base + 64);
    EXPECT_EQ(reinterpret_cast<UPtr>(allocator.allocate(184)), base + 72);
    EXPECT_EQ(allocator.allocate(1), nullptr);
    EXPECT_EQ(allocator.allocate(~0ull), nullptr);
    allocator.reset();
    EXPECT_EQ(reinterpret_cast<UPtr>(allocator.allocate(256)), base);
}

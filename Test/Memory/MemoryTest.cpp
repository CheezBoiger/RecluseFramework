//
#include <gtest/gtest.h>
#include <Recluse/Memory/MemoryArena.hpp>
#include <Recluse/Structures/LinkedList.hpp>

TEST(MemoryTest, MemoryArenaStaticAllocate)
{
    using namespace Recluse;
    ArenaAllocator<1024> memoryArena;
    const int varTest = 42;

    const float floatTest = 5.234f;
    struct TestStruct { int v; char f; };

    struct TestStruct* mo = memoryArena.allocateType<struct TestStruct>();
    int* t0 = memoryArena.allocateType<int>();

    *t0 = varTest;

    float* t1 = memoryArena.allocateType<float>();

    *t1 = floatTest;

    struct TestStruct* t2 = memoryArena.allocateType<struct TestStruct>(2);

    EXPECT_EQ(varTest, *t0);
    EXPECT_EQ(floatTest, *t1);
}

TEST(MemoryTest, MemoryArenaDynamic)
{
    using namespace Recluse;
    // Simple scratch memory, re-sizes to 32 byte allocations.
    ArenaAllocator<8, true> alloc;

    U64* c0 = alloc.allocateType<U64>();
    ASSERT_NE(c0, nullptr);
    *c0 = 42;
    U64* c1 = alloc.allocateType<U64>();
    ASSERT_NE(c1, nullptr);
    *c1 = 35;
    U64* c2 = alloc.allocateType<U64>();
    ASSERT_NE(c2, nullptr);
    *c2 = 900;
    U64* c3 = alloc.allocateType<U64>();
    ASSERT_NE(c3, nullptr);
    *c3 = 1030;

    U64* address = (U64*)alloc.getBaseAddress();

    EXPECT_EQ(42, address[0]);
    EXPECT_EQ(35, address[1]);
    EXPECT_EQ(900, address[2]);
    EXPECT_EQ(1030, address[3]);
}

TEST(MemoryTest, MemoryArenaDynamicHuge)
{
    using namespace Recluse;
    ArenaAllocator<8, true> alloc;

    for (u32 i = 0; i < 10000; ++i)
    {
        U64* ptr = alloc.allocateType<U64>();
        ASSERT_NE(ptr, nullptr);
        *ptr = i;
    }

    U64* array = (U64*)alloc.getBaseAddress();
    for (u32 i = 0; i < 10000; ++i)
    {
        EXPECT_EQ(array[i], i);
    }
}

TEST(MemoryTest, MemoryArenaDynamicPaged)
{
    using namespace Recluse;
    // Simple scratch memory, re-sizes to 32 byte allocations. Paged to 4096
    ArenaAllocator<8, true, 4096ull> alloc;

    U64* c0 = alloc.allocateType<U64>();
    *c0 = 42;
    U64* c1 = alloc.allocateType<U64>();
    *c1 = 35;
    U64* c2 = alloc.allocateType<U64>();
    *c2 = 900;
    U64* c3 = alloc.allocateType<U64>();
    *c3 = 1030;

    U64* address = (U64*)alloc.getBaseAddress();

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

TEST(MemoryTest, SingleLinkedList)
{
    using namespace Recluse;
    allocator_t<malloc_strategy_t> allocator;
    Recluse::single_linked_list<Recluse::uint, Recluse::compare_equal<Recluse::uint>, 
        allocator_t<malloc_strategy_t>> list(allocator);
    list.push_front(0);
    list.push_front(1);
    list.push_front(2);

    EXPECT_EQ(list.get_current_size(), 3);
    
    EXPECT_TRUE(list.contains(2));
    
    list.clear();
    
    EXPECT_TRUE(list.empty());
}
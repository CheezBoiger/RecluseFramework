
#include <Recluse/Structures/LinkedList.hpp>
#include <Recluse/Structures/HashTable.hpp>
#include <gmock/gmock.h>

using namespace Recluse;

TEST(StructureTest, TestFixedMap)
{
    allocator_t<malloc_strategy_t> allocator;
    fixed_unordered_map<int, char, 8> stuff(allocator);
    stuff[1] = 'c';
    stuff[2] = 'd';
    stuff[1] = 's';

    auto& it = stuff.find(1);
    EXPECT_NE(it, stuff.end());
    EXPECT_EQ(*it, 's');
    
    auto& ff = stuff.find(2);
    EXPECT_NE(ff, stuff.end());
    EXPECT_EQ(*ff, 'd');

    auto& mm = stuff.find(128);
    EXPECT_EQ(mm, stuff.end());
}

TEST(StructureTest, FixedMapBig)
{
    allocator_t<malloc_strategy_t> allocator;
    fixed_unordered_map<int, std::string, 500, true, std::hash<int>, allocator_t<malloc_strategy_t>> little;
    
    for (uint i = 0; i < 100; ++i)
    {
        little[i] = std::to_string(i);
    }

    for (uint i = 0; i < 100; ++i)
    {
        auto it = little.find(i);
        EXPECT_NE(it, little.end());
        EXPECT_EQ(*it, std::to_string(i));
    }
}

TEST(StructureTest, SingleLinkedList)
{
    using namespace Recluse;
    allocator_t<malloc_strategy_t> allocator;
    Recluse::single_linked_list<Recluse::uint, Recluse::compare_equal<Recluse::uint>, 
        allocator_t<malloc_strategy_t>, allocator_t<malloc_strategy_t>&> list(allocator);
    list.push_front(0);
    list.push_front(1);
    list.push_front(2);
    list.push_front(3);

    EXPECT_EQ(list.get_current_size(), 4);
    
    EXPECT_TRUE(list.contains(2));

    for (auto& it : list)
    {
        EXPECT_NE(it, 0xf);
    }
    
    list.clear();
    
    EXPECT_TRUE(list.empty());
}
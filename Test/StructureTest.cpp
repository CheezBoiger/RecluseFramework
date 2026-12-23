
#include <Recluse/Memory/LinearAllocationStrategy.hpp>
#include <Recluse/Structures/LinkedList.hpp>
#include <Recluse/Structures/HashTable.hpp>
#include <Recluse/Structures/RBTree.hpp>
#include <Recluse/Structures/LifetimeCache.hpp>
#include <gmock/gmock.h>
#include <set>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

using namespace Recluse;

struct ConstantHash
{
    std::size_t operator()(int) const { return 0; }
};

struct NonDefaultValue
{
    explicit NonDefaultValue(int value) : value(value) { }
    int value;
};

struct TrackedValue
{
    explicit TrackedValue(int value) : value(value) { ++alive; }
    TrackedValue(const TrackedValue& other) : value(other.value) { ++alive; }
    TrackedValue(TrackedValue&& other) noexcept : value(other.value) { ++alive; }
    TrackedValue& operator=(const TrackedValue& other) { value = other.value; return *this; }
    ~TrackedValue() { --alive; }

    static int alive;
    int value;
};

int TrackedValue::alive = 0;

template<typename Tree>
void verifyRedBlackTreeFixupMode(RBTreeFixupMode mode)
{
    Tree tree(mode, allocator_t<malloc_strategy_t>());
    for (int value = 0; value < 256; ++value)
    {
        tree.insert(value);
        EXPECT_TRUE(tree.find(value));
    }

    const RBTreeFixupMode otherMode = mode == RBTreeFixupMode::Iterative
        ? RBTreeFixupMode::Recursive
        : RBTreeFixupMode::Iterative;
    tree.setFixupMode(otherMode);
    EXPECT_EQ(tree.fixupMode(), otherMode);

    for (int value = 0; value < 256; value += 2)
    {
        tree.remove(value);
        EXPECT_FALSE(tree.find(value));
    }

    for (int value = 1; value < 256; value += 2)
        EXPECT_TRUE(tree.find(value));
    EXPECT_EQ(tree.size(), 128u);

    for (int value = 1; value < 256; ++value)
        tree.remove(value);
    EXPECT_EQ(tree.size(), 0u);
}

TEST(StructureTest, RedBlackTreeSupportsBothFixupModes)
{
    verifyRedBlackTreeFixupMode<RBTree<int>>(RBTreeFixupMode::Iterative);
    verifyRedBlackTreeFixupMode<RBTree<int>>(RBTreeFixupMode::Recursive);
}

TEST(StructureTest, LifetimeCacheCopyConstructorCreatesIndependentCache)
{
    lifetime_cache<int, int> original;
    original.insert(1, 10);
    original.update_tick();
    original.insert(2, 20);

    lifetime_cache<int, int> copy(original);
    ASSERT_FALSE(copy.empty());
    U32 copiedValueSum = 0;
    copy.for_each([&copiedValueSum](int, int value) { copiedValueSum += value; });
    EXPECT_EQ(copiedValueSum, 30u);

    U32 removedValueSum = 0;
    copy.update_tick();
    copy.check(2, 1, [&removedValueSum](int, int value) { removedValueSum += value; });
    EXPECT_EQ(removedValueSum, 30u);
    EXPECT_TRUE(copy.empty());
    EXPECT_FALSE(original.empty());
}

TEST(StructureTest, LifetimeCacheMoveConstructorTransfersOwnership)
{
    lifetime_cache<int, int> original;
    original.insert(7, 42);

    lifetime_cache<int, int> moved(std::move(original));
    EXPECT_TRUE(original.empty());
    ASSERT_FALSE(moved.empty());
    EXPECT_TRUE(moved.in_cache(7));

    U32 removedCount = 0;
    moved.check(1, 0, [&removedCount](int key, int data)
    {
        EXPECT_EQ(key, 7);
        EXPECT_EQ(data, 42);
        ++removedCount;
    });
    EXPECT_EQ(removedCount, 1u);
    EXPECT_TRUE(moved.empty());
}

TEST(StructureTest, TestFixedMap)
{
    allocator_t<malloc_strategy_t> allocator;
    fixed_unordered_map<int, char, 8> stuff(allocator);

    EXPECT_EQ(stuff.size(), 0);
    stuff[1] = 'c';
    stuff[2] = 'd';
    stuff[1] = 's';

    auto it = stuff.find(1);
    ASSERT_NE(it, stuff.end());
    EXPECT_EQ(*it, 's');

    auto ff = stuff.find(2);
    ASSERT_NE(ff, stuff.end());
    EXPECT_EQ(*ff, 'd');

    EXPECT_EQ(stuff.find(128), stuff.end());
    EXPECT_EQ(stuff.size(), 2);
}

TEST(StructureTest, FixedMapHandlesCollisionsAndUpdates)
{
    fixed_unordered_map<int, std::string, 4, false, ConstantHash> map;

    map.insert(1, "one");
    map.insert(2, "two");
    map.insert(3, "three");
    map.insert(2, "updated");

    EXPECT_EQ(map.size(), 3);
    ASSERT_NE(map.find(1), map.end());
    EXPECT_EQ(*map.find(1), "one");
    ASSERT_NE(map.find(2), map.end());
    EXPECT_EQ(*map.find(2), "updated");
    ASSERT_NE(map.find(3), map.end());
    EXPECT_EQ(*map.find(3), "three");
    EXPECT_EQ(map.find(4), map.end());
}

TEST(StructureTest, ResizableFixedMapPreservesValuesAndIterates)
{
    fixed_unordered_map<int, std::string, 2, true> map;

    map[0] = "zero";
    map[1] = "one";
    map[2] = "two";

    EXPECT_EQ(map.size(), 3);
    for (int key = 0; key < 3; ++key)
    {
        auto it = map.find(key);
        ASSERT_NE(it, map.end());
        EXPECT_EQ(*it, key == 0 ? "zero" : key == 1 ? "one" : "two");
    }

    std::set<std::string> values;
    for (const auto& value : map)
    {
        values.insert(value);
    }
    const std::set<std::string> expectedValues = { "zero", "one", "two" };
    EXPECT_EQ(values, expectedValues);
}

TEST(StructureTest, FixedMapCopyConstructorCreatesIndependentCopy)
{
    fixed_unordered_map<int, std::string, 2, true> original;
    original[1] = "one";
    original[2] = "two";
    original[3] = "three";

    fixed_unordered_map<int, std::string, 2, true> copy(original);
    ASSERT_EQ(copy.size(), original.size());
    auto copiedOne = copy.find(1);
    ASSERT_NE(copiedOne, copy.end());
    EXPECT_EQ(*copiedOne, "one");
    auto copiedTwo = copy.find(2);
    ASSERT_NE(copiedTwo, copy.end());
    EXPECT_EQ(*copiedTwo, "two");
    auto copiedThree = copy.find(3);
    ASSERT_NE(copiedThree, copy.end());
    EXPECT_EQ(*copiedThree, "three");

    copy[1] = "changed";
    EXPECT_EQ(*copy.find(1), "changed");
    EXPECT_EQ(*original.find(1), "one");
}

TEST(StructureTest, FixedMapCopyAssignmentReplacesContents)
{
    fixed_unordered_map<int, std::string, 2, true> source;
    source[4] = "four";
    source[5] = "five";
    source[6] = "six";

    fixed_unordered_map<int, std::string, 2, true> destination;
    destination[99] = "old";
    destination = source;

    ASSERT_EQ(destination.size(), source.size());
    EXPECT_EQ(destination.find(99), destination.end());
    auto copiedFour = destination.find(4);
    ASSERT_NE(copiedFour, destination.end());
    EXPECT_EQ(*copiedFour, "four");
    auto copiedFive = destination.find(5);
    ASSERT_NE(copiedFive, destination.end());
    EXPECT_EQ(*copiedFive, "five");
    auto copiedSix = destination.find(6);
    ASSERT_NE(copiedSix, destination.end());
    EXPECT_EQ(*copiedSix, "six");

    destination[4] = "changed";
    EXPECT_EQ(*destination.find(4), "changed");
    EXPECT_EQ(*source.find(4), "four");

    destination = destination;
    EXPECT_EQ(destination.size(), 3);
    EXPECT_EQ(*destination.find(5), "five");
}

TEST(StructureTest, FixedMapSupportsNonDefaultConstructibleValuesAndConstAccess)
{
    fixed_unordered_map<int, NonDefaultValue, 2> map;
    auto inserted = map.insert(7, NonDefaultValue(42));
    ASSERT_NE(inserted, map.end());

    const auto& constMap = map;
    auto found = constMap.find(7);
    ASSERT_NE(found, constMap.end());
    EXPECT_EQ(found->value, 42);
    EXPECT_EQ(constMap[7].value, 42);
    fixed_unordered_map<int, NonDefaultValue, 2> copy(map);
    EXPECT_EQ(copy.find(7)->value, 42);
    static_assert(std::is_same<decltype(*constMap.begin()), const NonDefaultValue&>::value,
        "const map iteration must not expose mutable values");
}

TEST(StructureTest, FixedMapCanInsertAliasedValueWhileGrowing)
{
    fixed_unordered_map<int, std::string, 1, true> map;
    map[1] = "one";
    const std::string& existingValue = *map.find(1);

    auto inserted = map.insert(2, existingValue);
    ASSERT_NE(inserted, map.end());
    EXPECT_EQ(*inserted, "one");
    EXPECT_EQ(map.size(), 2);
}

TEST(StructureTest, FixedMapHandlesZeroAndFullCapacity)
{
    fixed_unordered_map<int, std::string, 0> emptyMap;
    EXPECT_EQ(emptyMap.find(1), emptyMap.end());
    EXPECT_EQ(emptyMap.insert(1, "one"), emptyMap.end());
    EXPECT_THROW(emptyMap[1], std::length_error);

    fixed_unordered_map<int, std::string, 1> oneSlot;
    ASSERT_NE(oneSlot.insert(1, "one"), oneSlot.end());
    EXPECT_EQ(oneSlot.insert(2, "two"), oneSlot.end());
    EXPECT_THROW(oneSlot[2], std::length_error);
    EXPECT_EQ(oneSlot.size(), 1);
}

TEST(StructureTest, FixedMapDestroysEntriesWhenResizingAndCopying)
{
    EXPECT_EQ(TrackedValue::alive, 0);
    {
        fixed_unordered_map<int, TrackedValue, 1, true> map;
        map.insert(1, TrackedValue(1));
        map.insert(2, TrackedValue(2));
        map.insert(3, TrackedValue(3));
        EXPECT_EQ(TrackedValue::alive, 3);

        fixed_unordered_map<int, TrackedValue, 1, true> copy(map);
        EXPECT_EQ(TrackedValue::alive, 6);
        copy = map;
        EXPECT_EQ(TrackedValue::alive, 6);
    }
    EXPECT_EQ(TrackedValue::alive, 0);
}

TEST(StructureTest, FixedMapMoveOperationsTransferValuesSafely)
{
    fixed_unordered_map<int, std::string, 2, true> source;
    source[1] = "one";
    source[2] = "two";
    source[3] = "three";

    fixed_unordered_map<int, std::string, 2, true> moved(std::move(source));
    EXPECT_EQ(moved.size(), 3);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(*moved.find(1), "one");
    EXPECT_EQ(*moved.find(3), "three");

    fixed_unordered_map<int, std::string, 2, true> destination;
    destination[99] = "old";
    destination = std::move(moved);
    EXPECT_EQ(destination.size(), 3);
    EXPECT_TRUE(moved.empty());
    EXPECT_EQ(destination.find(99), destination.end());
    EXPECT_EQ(*destination.find(2), "two");
}

TEST(StructureTest, AllocatorStrategiesOwnAndMoveTheirBackingMemory)
{
    static_assert(!std::is_copy_constructible<allocator_t<malloc_strategy_t>>::value,
        "allocator copies must not alias strategy state");
    static_assert(!std::is_copy_assignable<allocator_t<malloc_strategy_t>>::value,
        "allocator copies must not alias strategy state");

    LinearAllocator source(true, 0ull, 256ull);
    ASSERT_TRUE(source.is_initialized());
    void* sourceAllocation = source.allocate(32, 16);
    ASSERT_NE(sourceAllocation, nullptr);

    const UPtr sourceBase = source.get_base_address();
    LinearAllocator destination(true, 0ull, 128ull);
    ASSERT_TRUE(destination.is_initialized());
    destination = std::move(source);

    EXPECT_FALSE(source.is_initialized());
    EXPECT_EQ(destination.get_base_address(), sourceBase);
    EXPECT_EQ(destination.get_total_size_bytes(), 256ull);
    EXPECT_NE(destination.allocate(32, 16), nullptr);

    malloc_allocator_t mallocAllocator(malloc_strategy_t{});
    EXPECT_EQ(mallocAllocator.allocate(24, 3), nullptr);
    EXPECT_EQ(mallocAllocator.get_last_error(), RecluseResult_InvalidArgs);
    EXPECT_EQ(mallocAllocator.allocate(~0ull, 16), nullptr);
    EXPECT_EQ(mallocAllocator.get_last_error(), RecluseResult_OutOfMemory);

    void* alignedAllocation = mallocAllocator.allocate(24, 16);
    ASSERT_NE(alignedAllocation, nullptr);
    EXPECT_EQ(reinterpret_cast<UPtr>(alignedAllocation) % 16, 0ull);
    mallocAllocator.free(alignedAllocation);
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
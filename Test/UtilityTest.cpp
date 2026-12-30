#include <gtest/gtest.h>

#include <Recluse/Utility.hpp>
#include <limits>
#include <string>
#include <utility>

using namespace Recluse;

TEST(ReferenceTest, DefaultAndBasicCounterOperations)
{
    reference_t reference;

    EXPECT_EQ(reference.get(), 1);
    EXPECT_TRUE(reference.has_references());

    reference.add(4);
    EXPECT_EQ(reference.get(), 5);
    EXPECT_EQ(reference.release(2), 3);
    EXPECT_EQ(reference.release(10), 0);
    EXPECT_FALSE(reference.has_references());
}

TEST(ReferenceTest, ResetAndIntegerAssignmentClampNegativeValues)
{
    reference_t reference;

    reference.reset();
    EXPECT_FALSE(reference.has_references());

    reference = 12;
    EXPECT_EQ(reference.get(), 12);

    reference = -5;
    EXPECT_EQ(reference.get(), 0);
}

TEST(ReferenceTest, AdditionIsClampedAtSignedLimit)
{
    reference_t reference;
    reference = std::numeric_limits<I32>::max() - 2;

    reference.add(10);

    EXPECT_EQ(reference.get(), std::numeric_limits<I32>::max());
}

TEST(ReferenceTest, CopyAndMoveOperationsAreIndependent)
{
    reference_t original;
    original.add(5);

    reference_t copied(original);
    original.add();
    EXPECT_EQ(original.get(), 7);
    EXPECT_EQ(copied.get(), 6);

    copied = original;
    EXPECT_EQ(copied.get(), 7);

    reference_t moved(std::move(original));
    EXPECT_EQ(moved.get(), 7);
    EXPECT_EQ(original.get(), 0);

    reference_t movedByAssignment;
    movedByAssignment = std::move(moved);
    EXPECT_EQ(movedByAssignment.get(), 7);
    EXPECT_EQ(moved.get(), 0);
}

TEST(ReferenceTest, CopyAndMoveSelfAssignmentAreSafe)
{
    reference_t reference;
    reference.add(3);

    reference = reference;
    reference = std::move(reference);

    EXPECT_EQ(reference.get(), 4);
}

TEST(RefTest, HoldsCopiedAndMovedObjects)
{
    ref_t<std::string> copied("copied");
    EXPECT_EQ(copied.get(), "copied");
    EXPECT_EQ(copied(), "copied");

    std::string value = "moved";
    ref_t<std::string> moved(std::move(value));
    EXPECT_EQ(moved.get(), "moved");

    const ref_t<std::string>& constRef = moved;
    EXPECT_EQ(constRef.get(), "moved");
}

TEST(RefTest, CopyAndMoveCopyCounterAndObject)
{
    ref_t<std::string> original("original");
    original.add(3);

    ref_t<std::string> copied(original);
    EXPECT_EQ(copied.get(), "original");
    EXPECT_EQ(copied.get_reference_count(), 4);

    ref_t<std::string> moved(std::move(original));
    EXPECT_EQ(moved.get(), "original");
    EXPECT_EQ(moved.get_reference_count(), 4);
    EXPECT_EQ(original.get_reference_count(), 0);
}

TEST(RefTest, ObjectAssignmentResetsCounter)
{
    ref_t<std::string> reference("before");
    reference.add(5);

    reference = std::string("after");
    EXPECT_EQ(reference.get(), "after");
    EXPECT_EQ(reference.get_reference_count(), 0);

    reference.add();
    reference = "copy";
    EXPECT_EQ(reference.get(), "copy");
    EXPECT_EQ(reference.get_reference_count(), 0);
}

TEST(RefTest, RefAssignmentCopiesOrMovesObjectAndCounter)
{
    ref_t<std::string> source("source");
    source.add(2);

    ref_t<std::string> copy("copy");
    copy = source;
    EXPECT_EQ(copy.get(), "source");
    EXPECT_EQ(copy.get_reference_count(), 3);

    ref_t<std::string> destination("destination");
    destination = std::move(source);
    EXPECT_EQ(destination.get(), "source");
    EXPECT_EQ(destination.get_reference_count(), 3);
    EXPECT_EQ(source.get_reference_count(), 0);
}
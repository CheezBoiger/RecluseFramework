#include <Recluse/Math/Bounds2D.hpp>
#include <Recluse/Math/Bounds3D.hpp>
#include <Recluse/Math/Frustum.hpp>
#include <Recluse/Math/MathCommons.hpp>
#include <Recluse/Math/Matrix22.hpp>
#include <Recluse/Math/Matrix33.hpp>
#include <Recluse/Math/Matrix43.hpp>
#include <Recluse/Math/Matrix44.hpp>
#include <Recluse/Math/Plane.hpp>
#include <Recluse/Math/Quaternion.hpp>
#include <Recluse/Math/Ray.hpp>
#include <Recluse/Math/Transformations.hpp>
#include <Recluse/Math/half.hpp>
#include <gtest/gtest.h>
#include <cmath>
#include <limits>

using namespace Recluse;
using namespace Recluse::Math;

namespace {

constexpr float kTolerance = 0.00001f;

void expectFloat2(const Float2& actual, float x, float y)
{
    EXPECT_NEAR(actual.x, x, kTolerance);
    EXPECT_NEAR(actual.y, y, kTolerance);
}

void expectFloat3(const Float3& actual, float x, float y, float z)
{
    EXPECT_NEAR(actual.x, x, kTolerance);
    EXPECT_NEAR(actual.y, y, kTolerance);
    EXPECT_NEAR(actual.z, z, kTolerance);
}

void expectFloat4(const Float4& actual, float x, float y, float z, float w)
{
    EXPECT_NEAR(actual.x, x, kTolerance);
    EXPECT_NEAR(actual.y, y, kTolerance);
    EXPECT_NEAR(actual.z, z, kTolerance);
    EXPECT_NEAR(actual.w, w, kTolerance);
}

void expectMatrix44(const Matrix44& actual, const float (&expected)[16])
{
    for (U32 i = 0; i < 16; ++i)
        EXPECT_NEAR(actual[i], expected[i], kTolerance) << "element " << i;
}

} // namespace

TEST(MathScalarTest, IntegerHelpersCoverBoundaries)
{
    EXPECT_TRUE(isOdd(7));
    EXPECT_TRUE(isEven(0));
    EXPECT_FALSE(isPowerOf2(0));
    EXPECT_FALSE(isPowerOf2(-2));
    EXPECT_TRUE(isPowerOf2(1));
    EXPECT_TRUE(isPowerOf2(1024));
    EXPECT_FALSE(isPowerOf2(1023));
    EXPECT_EQ(divUp(9, 4), 3);
    EXPECT_EQ(divUp(8, 4), 2);
    EXPECT_EQ(isqrt(0), 0u);
    EXPECT_EQ(isqrt(15), 3u);
    EXPECT_EQ(isqrt(16), 4u);
    EXPECT_EQ(isqrt(std::numeric_limits<U32>::max()), 65535u);
    EXPECT_EQ(popcount32(0u), 0u);
    EXPECT_EQ(popcount32(0xf0f0f0f0u), 16u);
    EXPECT_EQ(popcount32(0xffffffffu), 32u);
}

TEST(MathScalarTest, InterpolationClampingAndAngles)
{
    EXPECT_FLOAT_EQ(minimum(-2.0f, 4.0f), -2.0f);
    EXPECT_FLOAT_EQ(maximum(-2.0f, 4.0f), 4.0f);
    EXPECT_FLOAT_EQ(clamp(-2.0f, 0.0f, 1.0f), 0.0f);
    EXPECT_FLOAT_EQ(clamp(0.5f, 0.0f, 1.0f), 0.5f);
    EXPECT_FLOAT_EQ(clamp(2.0f, 0.0f, 1.0f), 1.0f);
    EXPECT_FLOAT_EQ(lerp(2.0f, 10.0f, 0.25f), 4.0f);
    EXPECT_NEAR(deg2Rad(180.0f), static_cast<float>(R_CONST_PI), kTolerance);
    EXPECT_NEAR(rad2Deg(static_cast<float>(R_CONST_PI_HALF)), 90.0f, kTolerance);
}

TEST(MathVectorTest, Float2Operations)
{
    const Float2 a(3.0f, 4.0f);
    expectFloat2(a + Float2(-1.0f, 2.0f), 2.0f, 6.0f);
    EXPECT_FLOAT_EQ(dot(a, Float2(2.0f, -1.0f)), 2.0f);
    EXPECT_FLOAT_EQ(length(a), 5.0f);
    expectFloat2(normalize(a), 0.6f, 0.8f);
    EXPECT_FALSE(any(Float2(0.0f, 0.0f)));
    EXPECT_TRUE(any(Float2(0.0f, 1.0f)));
    EXPECT_FALSE(all(Float2(0.0f, 1.0f)));
}

TEST(MathVectorTest, Float3ProductsAndNormalization)
{
    const Float3 x(1.0f, 0.0f, 0.0f);
    const Float3 y(0.0f, 1.0f, 0.0f);
    expectFloat3(cross(x, y), 0.0f, 0.0f, 1.0f);
    expectFloat3(cross(y, x), 0.0f, 0.0f, -1.0f);
    EXPECT_FLOAT_EQ(dot(x, y), 0.0f);
    EXPECT_FLOAT_EQ(length2(Float3(2.0f, 3.0f, 6.0f)), 49.0f);
    expectFloat3(normalize(Float3(0.0f, 3.0f, 4.0f)), 0.0f, 0.6f, 0.8f);
    EXPECT_TRUE(all(Float3(1.0f, -2.0f, 3.0f)));
    EXPECT_FALSE(any(Float3()));
}

TEST(MathVectorTest, Float3DependentOperationsUseAllComponents)
{
    EXPECT_FLOAT_EQ(dist(Float3(1.0f, 2.0f, 3.0f), Float3(1.0f, 2.0f, 8.0f)), 5.0f);
    expectFloat3(reflect(Float3(0.0f, 0.0f, -1.0f), Float3(0.0f, 0.0f, 1.0f)),
                 0.0f, 0.0f, 1.0f);
    expectFloat3(refract(Float3(0.0f, 0.0f, -1.0f), Float3(0.0f, 0.0f, 1.0f), 0.5f),
                 0.0f, 0.0f, -1.0f);
    const Quaternion rotation = angleAxis(Float3(0.0f, 1.0f, 0.0f), static_cast<float>(R_CONST_PI_HALF));
    expectFloat3(rotation * Float3(1.0f, 0.0f, 0.0f), 0.0f, 0.0f, -1.0f);
}

TEST(MathVectorTest, Float4ArithmeticAndColorConversion)
{
    const Float4 value(1.0f, 2.0f, 2.0f, 4.0f);
    expectFloat4(value + Float4(2.0f, -1.0f, 1.0f, 0.0f), 3.0f, 1.0f, 3.0f, 4.0f);
    EXPECT_FLOAT_EQ(dot(value, value), 25.0f);
    expectFloat4(normalize(value), 0.2f, 0.4f, 0.4f, 0.8f);
    expectFloat4(colorToFloat(Color4(255, 0, 255, 255)), 1.0f, 0.0f, 1.0f, 1.0f);
    const Color4 color = floatToColor(Float4(1.0f, 0.0f, 1.0f, 1.0f));
    EXPECT_EQ(color.r, 255);
    EXPECT_EQ(color.g, 0);
    EXPECT_EQ(color.b, 255);
    EXPECT_EQ(color.a, 255);
}

TEST(MathVectorTest, ReflectAndRefractInTwoDimensions)
{
    expectFloat2(reflect(Float2(1.0f, -1.0f), Float2(0.0f, 1.0f)), 1.0f, 1.0f);
    expectFloat2(refract(Float2(0.0f, -1.0f), Float2(0.0f, 1.0f), 0.5f), 0.0f, -1.0f);
    expectFloat2(refract(Float2(1.0f, 0.0f), Float2(0.0f, 1.0f), 2.0f), 0.0f, 0.0f);
}

TEST(MathMatrixTest, Matrix22DeterminantAndIdentity)
{
    const Matrix22 matrix(1.0f, 2.0f, 3.0f, 4.0f);
    EXPECT_FLOAT_EQ(determinant(matrix), -2.0f);
    const Matrix22 identity = Matrix22::identity();
    EXPECT_FLOAT_EQ(identity(0, 0), 1.0f);
    EXPECT_FLOAT_EQ(identity(0, 1), 0.0f);
    EXPECT_FLOAT_EQ(identity(1, 0), 0.0f);
    EXPECT_FLOAT_EQ(identity(1, 1), 1.0f);
    const Matrix22 product = matrix * Matrix22(5.0f, 6.0f, 7.0f, 8.0f);
    EXPECT_FLOAT_EQ(product(0, 0), 19.0f);
    EXPECT_FLOAT_EQ(product(0, 1), 22.0f);
    EXPECT_FLOAT_EQ(product(1, 0), 43.0f);
    EXPECT_FLOAT_EQ(product(1, 1), 50.0f);
}

TEST(MathMatrixTest, Matrix33DeterminantAndTranspose)
{
    const Matrix33 matrix(1.0f, 2.0f, 3.0f, 0.0f, 1.0f, 4.0f, 5.0f, 6.0f, 0.0f);
    EXPECT_FLOAT_EQ(determinant(matrix), 1.0f);
    const Matrix33 transposed = transpose(matrix);
    for (U32 row = 0; row < 3; ++row)
        for (U32 col = 0; col < 3; ++col)
            EXPECT_FLOAT_EQ(transposed(row, col), matrix(col, row));
    EXPECT_FLOAT_EQ(determinant(Matrix33::identity()), 1.0f);
}

TEST(MathMatrixTest, Matrix43ConvertsToHomogeneousMatrix)
{
    const Matrix43 matrix(1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f,
                          7.0f, 8.0f, 9.0f, 10.0f, 11.0f, 12.0f);
    const Matrix44 expanded = static_cast<Matrix44>(matrix);
    const float expected[] = { 1, 2, 3, 0, 4, 5, 6, 0, 7, 8, 9, 0, 10, 11, 12, 1 };
    expectMatrix44(expanded, expected);
}

TEST(MathMatrixTest, Matrix44TransposeDeterminantAndInverse)
{
    const Matrix44 matrix(2.0f, 0.0f, 0.0f, 0.0f,
                          0.0f, 4.0f, 0.0f, 0.0f,
                          0.0f, 0.0f, 5.0f, 0.0f,
                          0.0f, 0.0f, 0.0f, 1.0f);
    EXPECT_FLOAT_EQ(determinant(matrix), 40.0f);
    const float expectedInverse[] = { 0.5f, 0, 0, 0, 0, 0.25f, 0, 0, 0, 0, 0.2f, 0, 0, 0, 0, 1 };
    expectMatrix44(inverse(matrix), expectedInverse);
    const Matrix44 asymmetric(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
    const Matrix44 transposed = transpose(asymmetric);
    for (U32 row = 0; row < 4; ++row)
        for (U32 col = 0; col < 4; ++col)
            EXPECT_FLOAT_EQ(transposed(row, col), asymmetric(col, row));
}

TEST(MathMatrixTest, IdentityTranslationAndScaling)
{
    const Matrix44 identity = Matrix44::identity();
    const float expectedIdentity[] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    expectMatrix44(identity, expectedIdentity);
    const float expectedTranslation[] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 3, -2, 5, 1 };
    expectMatrix44(translate(identity, Float3(3.0f, -2.0f, 5.0f)), expectedTranslation);
    const float expectedScale[] = { 2, 0, 0, 0, 0, 3, 0, 0, 0, 0, 4, 0, 0, 0, 0, 1 };
    expectMatrix44(scale(identity, Float4(2.0f, 3.0f, 4.0f, 1.0f)), expectedScale);
}

TEST(MathMatrixTest, Matrix44MultiplicationAndPerspective)
{
    const Matrix44 matrix(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
    const Matrix44 diagonal(2, 0, 0, 0, 0, 3, 0, 0, 0, 0, 4, 0, 0, 0, 0, 1);
    const float expected[] = { 2, 6, 12, 4, 10, 18, 28, 8, 18, 30, 44, 12, 26, 42, 60, 16 };
    expectMatrix44(matrix * diagonal, expected);
    expectFloat4(matrix * Float4(1, 0, 0, 1), 5, 13, 21, 29);
    const float perspective[] = { 0.5f, 0, 0, 0, 0, 1, 0, 0, 0, 0, 2, 1, 0, 0, -2, 0 };
    expectMatrix44(perspectiveLH_Aspect(static_cast<float>(R_CONST_PI_HALF), 2.0f, 1.0f, 2.0f), perspective);
}

TEST(MathQuaternionTest, NormConjugateAndInverse)
{
    const Quaternion q(1.0f, 2.0f, 3.0f, 4.0f);
    EXPECT_FLOAT_EQ(norm2(q), 30.0f);
    EXPECT_NEAR(norm(normalize(q)), 1.0f, kTolerance);
    const Quaternion c = conjugate(q);
    EXPECT_FLOAT_EQ(c.x, -1.0f);
    EXPECT_FLOAT_EQ(c.y, -2.0f);
    EXPECT_FLOAT_EQ(c.z, -3.0f);
    EXPECT_FLOAT_EQ(c.w, 4.0f);
    const Quaternion inv = inverse(q);
    EXPECT_NEAR(inv.x, -1.0f / 30.0f, kTolerance);
    EXPECT_NEAR(inv.y, -2.0f / 30.0f, kTolerance);
    EXPECT_NEAR(inv.z, -3.0f / 30.0f, kTolerance);
    EXPECT_NEAR(inv.w, 4.0f / 30.0f, kTolerance);
}

TEST(MathQuaternionTest, AngleAxisAndIdentityMatrix)
{
    const Quaternion q = angleAxis(Float3(0.0f, 0.0f, 1.0f), static_cast<float>(R_CONST_PI));
    EXPECT_NEAR(q.x, 0.0f, kTolerance);
    EXPECT_NEAR(q.y, 0.0f, kTolerance);
    EXPECT_NEAR(q.z, 1.0f, kTolerance);
    EXPECT_NEAR(q.w, 0.0f, kTolerance);
    const float identity[] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    expectMatrix44(quatToMat44(Quaternion()), identity);
    const float rotation[] = { -1, 0, 0, 0, 0, -1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    expectMatrix44(quatToMat44(q), rotation);
    const Quaternion eulerZero = eulerToQuat(Float3());
    EXPECT_NEAR(eulerZero.w, 1.0f, kTolerance);
    expectFloat3(quatToEuler(eulerZero), 0.0f, 0.0f, 0.0f);
}

TEST(MathGeometryTest, Bounds2DContainmentAndIntersection)
{
    const Bounds2d outer{ Float2(0.0f, 0.0f), Float2(4.0f, 4.0f) };
    const Bounds2d inner{ Float2(1.0f, 1.0f), Float2(3.0f, 3.0f) };
    const Bounds2d touching{ Float2(4.0f, 1.0f), Float2(5.0f, 2.0f) };
    const Bounds2d separate{ Float2(5.0f, 5.0f), Float2(6.0f, 6.0f) };
    EXPECT_TRUE(contains(outer, inner));
    EXPECT_FALSE(contains(inner, outer));
    EXPECT_TRUE(intersects(outer, touching));
    EXPECT_FALSE(intersects(outer, separate));
}

TEST(MathGeometryTest, Bounds3DContainment)
{
    const Bounds3d outer{ Float3(-1.0f, -2.0f, -3.0f), Float3(3.0f, 4.0f, 5.0f) };
    const Bounds3d inner{ Float3(0.0f, 0.0f, 0.0f), Float3(1.0f, 1.0f, 1.0f) };
    EXPECT_TRUE(contains(outer, inner));
    EXPECT_FALSE(contains(inner, outer));
}

TEST(MathGeometryTest, PlaneDistance)
{
    const Plane plane(Float3(0.0f, 1.0f, 0.0f), 2.0f);
    EXPECT_FLOAT_EQ(plane.signedDistanceTo(Float3(0.0f, 3.0f, 0.0f)), 1.0f);
    EXPECT_FLOAT_EQ(plane.signedDistanceTo(Float3(0.0f, 1.0f, 0.0f)), -1.0f);
}

TEST(MathHalfTest, ConversionAndSpecialValues)
{
    using half_float::half;
    EXPECT_FLOAT_EQ(static_cast<float>(half(1.5f)), 1.5f);
    EXPECT_FLOAT_EQ(static_cast<float>(half(-2.0f)), -2.0f);
    EXPECT_TRUE(std::signbit(static_cast<float>(half(-0.0f))));
    EXPECT_TRUE(std::isinf(static_cast<float>(half(std::numeric_limits<float>::infinity()))));
    EXPECT_TRUE(std::isnan(static_cast<float>(half(std::numeric_limits<float>::quiet_NaN()))));
}

TEST(MathRegressionTest, Float3AdditionPreservesZ)
{
    expectFloat3(Float3(1.0f, 2.0f, 3.0f) + Float3(4.0f, 5.0f, 6.0f), 5.0f, 7.0f, 9.0f);
}

TEST(MathRegressionTest, Float3SubtractionPreservesZ)
{
    expectFloat3(Float3(4.0f, 5.0f, 6.0f) - Float3(1.0f, 2.0f, 3.0f), 3.0f, 3.0f, 3.0f);
}

TEST(MathRegressionTest, Bounds3DMeasures)
{
    const Bounds3d bounds{ Float3(-1.0f, -2.0f, -3.0f), Float3(3.0f, 4.0f, 5.0f) };
    expectFloat3(center(bounds), 1.0f, 1.0f, 1.0f);
    expectFloat3(extent(bounds), 4.0f, 6.0f, 8.0f);
    EXPECT_FLOAT_EQ(surfaceArea(bounds), 208.0f);
}

TEST(MathRegressionTest, RayPointPreservesZ)
{
    const Ray3d ray(Float3(1.0f, 2.0f, 3.0f), Float3(2.0f, -1.0f, 0.5f));
    expectFloat3(rayPoint(ray, 0.0f), 1.0f, 2.0f, 3.0f);
    expectFloat3(rayPoint(ray, 2.0f), 5.0f, 0.0f, 4.0f);
}

TEST(MathRegressionTest, Matrix22TransposePreservesBothOffDiagonalElements)
{
    const Matrix22 result = transpose(Matrix22(1.0f, 2.0f, 3.0f, 4.0f));
    EXPECT_FLOAT_EQ(result(0, 0), 1.0f);
    EXPECT_FLOAT_EQ(result(0, 1), 3.0f);
    EXPECT_FLOAT_EQ(result(1, 0), 2.0f);
    EXPECT_FLOAT_EQ(result(1, 1), 4.0f);
    const Matrix22 original = transpose(result);
    EXPECT_FLOAT_EQ(original(0, 1), 2.0f);
    EXPECT_FLOAT_EQ(original(1, 0), 3.0f);
}

TEST(MathRegressionTest, Bounds3DIntersectionIsSymmetric)
{
    const Bounds3d a{ Float3(0.0f, 0.0f, 0.0f), Float3(4.0f, 4.0f, 4.0f) };
    const Bounds3d b{ Float3(1.0f, 1.0f, 1.0f), Float3(2.0f, 2.0f, 6.0f) };
    EXPECT_TRUE(intersects(a, b));
    EXPECT_TRUE(intersects(b, a));
    const Bounds3d separated{ Float3(1.0f, 1.0f, 5.0f), Float3(2.0f, 2.0f, 6.0f) };
    EXPECT_FALSE(intersects(a, separated));
    EXPECT_FALSE(intersects(separated, a));
    const Bounds3d touching{ Float3(1.0f, 1.0f, 4.0f), Float3(2.0f, 2.0f, 6.0f) };
    EXPECT_TRUE(intersects(a, touching));
    EXPECT_TRUE(intersects(touching, a));
}

TEST(MathRegressionTest, SphereIntersectionUsesAllCoordinates)
{
    const BoundsSphere a{ Float3(0.0f, 0.0f, 0.0f), 1.0f };
    const BoundsSphere b{ Float3(0.0f, 0.0f, 5.0f), 1.0f };
    EXPECT_FALSE(intersects(a, b));
    EXPECT_FALSE(intersects(b, a));
    const BoundsSphere overlap{ Float3(0.0f, 0.0f, 1.5f), 1.0f };
    const BoundsSphere touching{ Float3(0.0f, 0.0f, 2.0f), 1.0f };
    EXPECT_TRUE(intersects(a, overlap));
    EXPECT_FALSE(intersects(a, touching));
}

TEST(MathRegressionTest, BoxSphereIntersectionUsesSphereCenter)
{
    const Bounds3d box{ Float3(9.0f, 9.0f, 9.0f), Float3(11.0f, 11.0f, 11.0f) };
    const BoundsSphere sphere{ Float3(10.0f, 10.0f, 10.0f), 0.5f };
    EXPECT_TRUE(intersects(box, sphere));
    EXPECT_TRUE(intersects(sphere, box));
    const BoundsSphere overlap{ Float3(11.5f, 10.0f, 10.0f), 1.0f };
    const BoundsSphere touching{ Float3(12.0f, 10.0f, 10.0f), 1.0f };
    const BoundsSphere separate{ Float3(10.0f, 10.0f, 13.0f), 1.0f };
    EXPECT_TRUE(intersects(box, overlap));
    EXPECT_TRUE(intersects(overlap, box));
    EXPECT_FALSE(intersects(box, touching));
    EXPECT_FALSE(intersects(box, separate));
    EXPECT_FALSE(intersects(separate, box));
}

TEST(MathRegressionTest, Popcount64AndBitReverse32)
{
    EXPECT_EQ(popcount64(0xf00000000000000full), 8u);
    EXPECT_EQ(popcount64(0ull), 0u);
    EXPECT_EQ(popcount64(std::numeric_limits<u64>::max()), 64u);
    EXPECT_EQ(bitReverse32(0u), 0u);
    EXPECT_EQ(bitReverse32(0xffffffffu), 0xffffffffu);
    EXPECT_EQ(bitReverse32(0x01234567u), 0xe6a2c480u);
    for (U32 bit = 0; bit < 32; ++bit)
    {
        EXPECT_EQ(popcount64(1ull << bit), 1u);
        EXPECT_EQ(popcount64(1ull << (bit + 32)), 1u);
        EXPECT_EQ(bitReverse32(1u << bit), 1u << (31 - bit));
    }
}

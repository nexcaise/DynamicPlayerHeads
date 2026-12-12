#include "gtest/gtest.h"

#include <cmath>

#include "dph/core/LocatorMath.h"

namespace dph::test {

namespace {

constexpr Rect Bar{100.0f, 20.0f, 400.0f, 16.0f};
constexpr Vec3 Local{0.0f, 64.0f, 0.0f};

/// A point `distance` blocks away at `angle` radians from straight ahead (+Z, yaw 0).
Vec3 pointAt(float angle, float distance) { return {std::sin(angle) * distance, 64.0f, std::cos(angle) * distance}; }

} // namespace

TEST(LocatorMathTest, CentersPlayerStraightAhead) {
    auto const placement = projectMarker(Bar, Local, {0.0f, 64.0f, 30.0f}, 0.0f);
    ASSERT_TRUE(placement.visible);
    EXPECT_NEAR(placement.centerX, 300.0f, 0.01f);
    EXPECT_NEAR(placement.centerY, 28.0f, 0.01f);
}

TEST(LocatorMathTest, MapsFieldOfViewEdgesToBarEdges) {
    float const sixtyDegrees = Pi / 3.0f;

    auto const east = projectMarker(Bar, Local, pointAt(sixtyDegrees, 20.0f), 0.0f);
    ASSERT_TRUE(east.visible);
    EXPECT_NEAR(east.centerX, 100.0f, 0.1f) << "east edge is the left side of the bar";

    auto const west = projectMarker(Bar, Local, pointAt(-sixtyDegrees, 20.0f), 0.0f);
    ASSERT_TRUE(west.visible);
    EXPECT_NEAR(west.centerX, 500.0f, 0.1f) << "west edge is the right side of the bar";

    EXPECT_FALSE(projectMarker(Bar, Local, pointAt(sixtyDegrees + 0.1f, 20.0f), 0.0f).visible);
}

TEST(LocatorMathTest, ScalesHeadsWithDistance) {
    auto const nearHead =
        projectMarker(Bar, Local, {0.0f, 64.0f, 30.0f}, 0.0f, DefaultHorizontalFov, 14.0f, 9.0f, 100.0f);
    auto const farHead =
        projectMarker(Bar, Local, {0.0f, 64.0f, 120.0f}, 0.0f, DefaultHorizontalFov, 14.0f, 9.0f, 100.0f);
    EXPECT_GT(nearHead.faceSize, farHead.faceSize);
    EXPECT_NEAR(farHead.faceSize, 9.0f, 0.01f);
}

TEST(LocatorMathTest, RejectsInvalidParameters) {
    Vec3 const target{0.0f, 64.0f, 30.0f};
    EXPECT_FALSE(projectMarker({0.0f, 0.0f, 0.0f, 10.0f}, Local, target, 0.0f).visible) << "empty bar";
    EXPECT_FALSE(projectMarker(Bar, Local, target, 0.0f, 0.0f).visible) << "zero field of view";
    EXPECT_FALSE(projectMarker(Bar, Local, {NAN, 64.0f, 0.0f}, 0.0f).visible) << "non-finite target";
}

TEST(LocatorMathTest, ProjectsCardinals) {
    Rect const bar{0.0f, 0.0f, 600.0f, 18.0f};
    auto const index = [](Cardinal direction) { return static_cast<std::size_t>(direction); };

    auto const south = projectCardinals(bar, 0.0f);
    EXPECT_TRUE(south[index(Cardinal::South)].visible);
    EXPECT_FALSE(south[index(Cardinal::East)].visible);

    auto const east = projectCardinals(bar, -Pi * 0.5f);
    EXPECT_TRUE(east[index(Cardinal::East)].visible);
    EXPECT_NEAR(east[index(Cardinal::East)].x, 300.0f, 0.01f);
}

} // namespace dph::test

#include "icefall/local_position.h"

#include <gtest/gtest.h>

// Tests sit inside the namespace they test, so names need no icefall:: prefix.
namespace icefall {

TEST(LocalPosition, DefaultsToOrigin) {
    const LocalPosition position;
    EXPECT_EQ(position.east_m, 0.0);
    EXPECT_EQ(position.north_m, 0.0);
    EXPECT_EQ(position.up_m, 0.0);
}

TEST(LocalPosition, DistanceToItselfIsZero) {
    const LocalPosition position{12.0, -7.0, 5.0};
    EXPECT_DOUBLE_EQ(distance_m(position, position), 0.0);
}

// 3-4-5 triangle: an answer we can check by hand.
TEST(LocalPosition, DistanceInThePlane) {
    const LocalPosition a{0.0, 0.0, 0.0};
    const LocalPosition b{3.0, 4.0, 0.0};
    EXPECT_DOUBLE_EQ(distance_m(a, b), 5.0);
}

// 2-3-6-7 is a whole-number 3D case: sqrt(4 + 9 + 36) = 7.
TEST(LocalPosition, DistanceIncludesHeight) {
    const LocalPosition a{1.0, 1.0, 1.0};
    const LocalPosition b{3.0, 4.0, 7.0};
    EXPECT_DOUBLE_EQ(distance_m(a, b), 7.0);
}

TEST(LocalPosition, DistanceIsTheSameBothWays) {
    const LocalPosition a{-10.0, 25.0, 5.0};
    const LocalPosition b{40.0, -3.0, 0.0};
    EXPECT_DOUBLE_EQ(distance_m(a, b), distance_m(b, a));
}

// A drone at 5 m straight above the beacon is 0 m away "on the ground".
TEST(LocalPosition, HorizontalDistanceIgnoresHeight) {
    const LocalPosition beacon{50.0, 30.0, 0.0};
    const LocalPosition drone_above{50.0, 30.0, 5.0};
    EXPECT_DOUBLE_EQ(horizontalDistance_m(beacon, drone_above), 0.0);
    EXPECT_DOUBLE_EQ(distance_m(beacon, drone_above), 5.0);
}

TEST(LocalPosition, HorizontalDistanceInThePlane) {
    const LocalPosition a{0.0, 0.0, 5.0};
    const LocalPosition b{3.0, 4.0, 0.0};
    EXPECT_DOUBLE_EQ(horizontalDistance_m(a, b), 5.0);
}

}  // namespace icefall

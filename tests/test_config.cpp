#include "icefall/config.h"

#include <gtest/gtest.h>

#include <cmath>

namespace icefall {

// Pins the agreed defaults, so changing one is a deliberate, visible decision.
TEST(Config, DefaultsMatchTheAgreedValues) {
    const Config config;
    EXPECT_EQ(config.field_size_east_m, 200.0);
    EXPECT_EQ(config.field_size_north_m, 100.0);
    EXPECT_EQ(config.strip_spacing_m, 40.0);
    EXPECT_EQ(config.height_m, 5.0);
    EXPECT_EQ(config.speed_mps, 5.0);
    EXPECT_EQ(config.beacon_range_m, 50.0);
    EXPECT_EQ(config.time_step_s, 0.1);
}

// A buried beacon is never more than half a strip spacing (sideways) from a strip.
// At flight height, the receiver must still reach that far over the ground,
// or the sweep could fly past a beacon without ever hearing it.
TEST(Config, DefaultsCannotMissABeaconBetweenStrips) {
    const Config config;
    const double ground_reach_m = std::sqrt(config.beacon_range_m * config.beacon_range_m -
                                            config.height_m * config.height_m);
    EXPECT_LE(config.strip_spacing_m / 2.0, ground_reach_m);
}

TEST(Config, OneTickMovesLessThanOneMetre) {
    const Config config;
    EXPECT_LT(config.speed_mps * config.time_step_s, 1.0);
}

}  // namespace icefall

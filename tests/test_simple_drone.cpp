#include "icefall/simple_drone.h"

#include <gtest/gtest.h>

namespace icefall {

// An unnamed namespace keeps these helpers private to this file, so another
// test file can have its own stepFor() without a clash at link time.
namespace {

void expectAt(const IVehicle& vehicle, const LocalPosition& expected) {
    // Floating-point maths is not exact; a nanometre is far below anything that matters.
    const double tolerance_m = 1e-9;
    const LocalPosition actual = vehicle.state().position;
    EXPECT_NEAR(actual.east_m, expected.east_m, tolerance_m);
    EXPECT_NEAR(actual.north_m, expected.north_m, tolerance_m);
    EXPECT_NEAR(actual.up_m, expected.up_m, tolerance_m);
}

// Rounds rather than truncates: 0.3 / 0.1 is 2.9999999999999996 in floating point,
// which a plain int conversion would turn into 2 steps instead of 3.
void stepFor(SimpleDrone& drone, double duration_s, double dt_s) {
    const int steps = static_cast<int>(duration_s / dt_s + 0.5);
    for (int i = 0; i < steps; ++i) {
        drone.step(dt_s);
    }
}

}  // namespace

TEST(SimpleDrone, StartsAtHome) {
    const SimpleDrone drone({10.0, 20.0, 0.0}, 5.0);
    expectAt(drone, {10.0, 20.0, 0.0});
}

TEST(SimpleDrone, StaysStillWithoutATarget) {
    SimpleDrone drone({0.0, 0.0, 0.0}, 5.0);
    stepFor(drone, 10.0, 0.1);
    expectAt(drone, {0.0, 0.0, 0.0});
}

TEST(SimpleDrone, MovesAtConstantSpeed) {
    SimpleDrone drone({0.0, 0.0, 0.0}, 5.0);
    drone.goTo({100.0, 0.0, 0.0});
    stepFor(drone, 1.0, 0.1);
    expectAt(drone, {5.0, 0.0, 0.0});
    stepFor(drone, 1.0, 0.1);
    expectAt(drone, {10.0, 0.0, 0.0});
}

// 3-4-5 again: 1 s at 5 m/s toward (30, 40) is 5 m along the diagonal.
TEST(SimpleDrone, FliesAStraightDiagonal) {
    SimpleDrone drone({0.0, 0.0, 0.0}, 5.0);
    drone.goTo({30.0, 40.0, 0.0});
    stepFor(drone, 1.0, 0.1);
    expectAt(drone, {3.0, 4.0, 0.0});
}

TEST(SimpleDrone, ClimbsStraightUp) {
    SimpleDrone drone({0.0, 0.0, 0.0}, 5.0);
    drone.goTo({0.0, 0.0, 5.0});
    stepFor(drone, 1.0, 0.1);
    expectAt(drone, {0.0, 0.0, 5.0});
}

TEST(SimpleDrone, ReachesWaypointExactly) {
    SimpleDrone drone({0.0, 0.0, 5.0}, 5.0);
    drone.goTo({12.0, 0.0, 5.0});
    stepFor(drone, 10.0, 0.1);
    expectAt(drone, {12.0, 0.0, 5.0});
}

// 1.2 m at 0.5 m per step: steps of 0.5, 0.5, then only 0.2.
TEST(SimpleDrone, DoesNotOvershootOnTheLastStep) {
    SimpleDrone drone({0.0, 0.0, 0.0}, 5.0);
    drone.goTo({1.2, 0.0, 0.0});
    for (int i = 0; i < 5; ++i) {
        drone.step(0.1);
        EXPECT_LE(drone.state().position.east_m, 1.2);
    }
    expectAt(drone, {1.2, 0.0, 0.0});
}

// One huge step (50 m of travel) must still stop on a target 1.2 m away.
TEST(SimpleDrone, DoesNotOvershootWithALargeTimeStep) {
    SimpleDrone drone({0.0, 0.0, 0.0}, 5.0);
    drone.goTo({1.2, 0.0, 0.0});
    drone.step(10.0);
    expectAt(drone, {1.2, 0.0, 0.0});
}

TEST(SimpleDrone, StaysOnTheWaypointAfterArriving) {
    SimpleDrone drone({0.0, 0.0, 0.0}, 5.0);
    drone.goTo({2.0, 0.0, 0.0});
    stepFor(drone, 10.0, 0.1);
    expectAt(drone, {2.0, 0.0, 0.0});
}

TEST(SimpleDrone, HoldStopsWhereItIs) {
    SimpleDrone drone({0.0, 0.0, 0.0}, 5.0);
    drone.goTo({100.0, 0.0, 0.0});
    stepFor(drone, 1.0, 0.1);
    drone.hold();
    stepFor(drone, 5.0, 0.1);
    expectAt(drone, {5.0, 0.0, 0.0});
}

TEST(SimpleDrone, NewGoToChangesCourse) {
    SimpleDrone drone({0.0, 0.0, 0.0}, 5.0);
    drone.goTo({100.0, 0.0, 0.0});
    stepFor(drone, 1.0, 0.1);
    drone.goTo({5.0, 100.0, 0.0});
    stepFor(drone, 1.0, 0.1);
    expectAt(drone, {5.0, 5.0, 0.0});
}

TEST(SimpleDrone, ReturnHomeFliesBackToStart) {
    SimpleDrone drone({10.0, 10.0, 0.0}, 5.0);
    drone.goTo({10.0, 60.0, 5.0});
    stepFor(drone, 20.0, 0.1);
    drone.returnHome();
    stepFor(drone, 20.0, 0.1);
    expectAt(drone, {10.0, 10.0, 0.0});
}

// The mission will only ever see an IVehicle, so check the drone works through one.
TEST(SimpleDrone, CanBeCommandedThroughTheInterface) {
    SimpleDrone drone({0.0, 0.0, 0.0}, 5.0);
    IVehicle& vehicle = drone;
    vehicle.goTo({0.0, 10.0, 0.0});
    stepFor(drone, 1.0, 0.1);
    expectAt(vehicle, {0.0, 5.0, 0.0});
}

}  // namespace icefall

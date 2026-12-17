#include "icefall/simple_drone.h"

namespace icefall {

SimpleDrone::SimpleDrone(const LocalPosition& home, double speed_mps)
    : home_(home), position_(home), target_(), speed_mps_(speed_mps) {}

VehicleState SimpleDrone::state() const {
    return VehicleState{position_};
}

void SimpleDrone::goTo(const LocalPosition& target) {
    target_ = target;
}

void SimpleDrone::hold() {
    target_.reset();
}

void SimpleDrone::returnHome() {
    goTo(home_);
}

void SimpleDrone::step(double dt_s) {
    if (!target_) {
        return;
    }
    moveTowardTarget(speed_mps_ * dt_s);
}

void SimpleDrone::moveTowardTarget(double max_move_m) {
    const LocalPosition& target = *target_;
    const double remaining_m = distance_m(position_, target);

    // Land exactly on the target rather than step past it; then hold there.
    if (remaining_m <= max_move_m) {
        position_ = target;
        target_.reset();
        return;
    }

    // Move the same fraction of the way along each axis, which keeps the path straight.
    const double fraction = max_move_m / remaining_m;
    position_.east_m += (target.east_m - position_.east_m) * fraction;
    position_.north_m += (target.north_m - position_.north_m) * fraction;
    position_.up_m += (target.up_m - position_.up_m) * fraction;
}

}  // namespace icefall

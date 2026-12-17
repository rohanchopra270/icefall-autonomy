#pragma once

#include "icefall/i_vehicle.h"
#include "icefall/local_position.h"

#include <optional>

namespace icefall {

// ROHAN:
// The simplest vehicle that can fly a search: straight lines at constant speed,
// no acceleration or wind, so tests can predict its position exactly.
class SimpleDrone : public IVehicle {
public:
    // speed_mps must be greater than 0.
    SimpleDrone(const LocalPosition& home, double speed_mps);

    VehicleState state() const override;
    void goTo(const LocalPosition& target) override;
    void hold() override;
    void returnHome() override;

    // ROHAN:
    // Not part of IVehicle: only a simulated drone needs someone to move its
    // clock forward; a real one moves on its own (decision D4).
    void step(double dt_s);

private:
    void moveTowardTarget(double max_move_m);

    LocalPosition home_;
    LocalPosition position_;
    // Empty means "holding": there is nowhere to go.
    std::optional<LocalPosition> target_;
    double speed_mps_;
};

}  // namespace icefall

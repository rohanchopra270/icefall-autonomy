#pragma once

#include "icefall/local_position.h"

namespace icefall {

// ROHAN:
// Only position for now; battery and link arrive in step 3 (decision D5).
struct VehicleState {
    LocalPosition position;
};

// ROHAN:
// The mission talks only to this, so a different drone (e.g. an ArduPilot one
// in step 5) can replace SimpleDrone without changing the mission.
class IVehicle {
public:
    // Virtual so that deleting a drone through an IVehicle pointer
    // also runs the drone's own clean-up.
    virtual ~IVehicle() = default;

    virtual VehicleState state() const = 0;

    // Commands return at once; the vehicle gets there over time (decision D4).
    virtual void goTo(const LocalPosition& target) = 0;
    virtual void hold() = 0;
    virtual void returnHome() = 0;
};

}  // namespace icefall

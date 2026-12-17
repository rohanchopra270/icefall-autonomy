#pragma once

// All engine names live in icefall:: so they cannot clash with MAVSDK
// or other libraries we add later (decision D13).
namespace icefall {

// ROHAN:
// Metres from the home point, so the engine never handles latitude/longitude;
// converting to GPS is the adapter's job (see docs/BUILD_SPEC.md).
struct LocalPosition {
    // Defaults to 0 because C++ leaves a plain double uninitialised (garbage).
    double east_m = 0.0;
    double north_m = 0.0;
    double up_m = 0.0;
};

// ROHAN:
// Straight-line 3D distance: what the beacon signal depends on.
double distance_m(const LocalPosition& a, const LocalPosition& b);

// ROHAN:
// Distance over the ground, ignoring height: what matters for "where to dig".
double horizontalDistance_m(const LocalPosition& a, const LocalPosition& b);

}  // namespace icefall

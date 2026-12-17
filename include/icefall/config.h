#pragma once

namespace icefall {

// ROHAN:
// Every tunable number in one place, so a run is fully described by one Config
// and a test can change one value without touching the code that uses it.
struct Config {
    // The field is a rectangle from (0, 0) to (field_size_east_m, field_size_north_m).
    double field_size_east_m = 200.0;
    double field_size_north_m = 100.0;

    // About the beacon receiver's useful width (docs/BUILD_SPEC.md, search planning).
    double strip_spacing_m = 40.0;

    // Low enough that the beacon is in range from the strips either side of it.
    double height_m = 5.0;

    double speed_mps = 5.0;
    double beacon_range_m = 50.0;

    // Small enough that the drone moves only 0.5 m per tick at 5 m/s.
    double time_step_s = 0.1;
};

}  // namespace icefall

#include "icefall/local_position.h"

#include <cmath>

namespace icefall {

double distance_m(const LocalPosition& a, const LocalPosition& b) {
    const double d_east_m = b.east_m - a.east_m;
    const double d_north_m = b.north_m - a.north_m;
    const double d_up_m = b.up_m - a.up_m;
    return std::sqrt(d_east_m * d_east_m + d_north_m * d_north_m + d_up_m * d_up_m);
}

double horizontalDistance_m(const LocalPosition& a, const LocalPosition& b) {
    const double d_east_m = b.east_m - a.east_m;
    const double d_north_m = b.north_m - a.north_m;
    return std::sqrt(d_east_m * d_east_m + d_north_m * d_north_m);
}

}  // namespace icefall

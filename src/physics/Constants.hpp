#pragma once

#include <numbers>

namespace physics::constants {
    inline constexpr double PI = std::numbers::pi;

    inline constexpr double MU_SUN = 1.32712440018e20;
    inline constexpr double MU_EARTH = 3.986004418e14;
    inline constexpr double MU_MARS = 4.282837e13;

    inline constexpr double AU = 149597870700.0;
    inline constexpr double DAY = 86400.0;
    inline constexpr double KM = 1000.0;

    inline constexpr double DEG_TO_RAD = PI / 180.0;
    inline constexpr double RAD_TO_DEG = 180.0 / PI;
}
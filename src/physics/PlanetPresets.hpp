#pragma once

#include <array>
#include <cstddef>

#include "Constants.hpp"

namespace physics {
    struct PlanetPreset {
        const char* name;
        double orbitalRadius;
    };

    inline constexpr std::array<PlanetPreset, 8> planets{{
        {"Mercury", 0.387 * constants::AU},
        {"Venus", 0.723 * constants::AU},
        {"Earth", 1.000 * constants::AU},
        {"Mars", 1.524 * constants::AU},
        {"Jupiter", 5.200 * constants::AU},
        {"Saturn", 9.580 * constants::AU},
        {"Uranus", 19.200 * constants::AU},
        {"Neptune", 30.050 * constants::AU}
    }};
}
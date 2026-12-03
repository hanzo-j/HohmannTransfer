#pragma once

#include <cmath>
#include "Vector2.hpp"

namespace physics {
    inline double meanMotion(double radius, double mu) {
        return std::sqrt(mu / (radius * radius * radius));
    }

    inline Vector2 circularOrbitPosition(
        double radius,
        double mu,
        double initialAngle,
        double time
    ) {
        const double theta = initialAngle + meanMotion(radius, mu) * time;

        return {
            radius * std::cos(theta),
            radius * std::sin(theta)
        };
    }
}
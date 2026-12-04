#pragma once

#include <cmath>
#include "Vector2.hpp"

#include "OrbitalState.hpp"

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

    inline OrbitalState circularOrbitState(
        double radius,
        double mu,
        double initialAngle,
        double time
    ) {
        const Vector2 position = circularOrbitPosition(radius, mu, initialAngle, time);
        const double n = meanMotion(radius, mu);

        const Vector2 velocity{
            -n * position.y,
            n * position.x
        };

        return {position, velocity};
    }
}
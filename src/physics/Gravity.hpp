#pragma once

#include <cmath>
#include <stdexcept>

#include "Vector2.hpp"
#include "OrbitalState.hpp"

namespace physics {
    inline Vector2 gravitationalAcceleration(
        const Vector2& position, double mu
    ) {
        const double r = position.norm();

        if (r <= 0.0) {
            throw std::domain_error("Invalid orbital radius");
        }

        return position * (-mu / (r * r * r));
    }

    inline double circularVelocity(double r, double mu) {
        return std::sqrt(mu / r);
    }

    inline double escapeVelocity(double r, double mu) {
        return std::sqrt(2.0 * mu / r);
    }

    inline double specificEnergy(
        const OrbitalState& state, double mu
    ) {
        return 0.5 * state.velocity.normSquared() - mu / state.position.norm();
    }

    inline double specificAngularMomentum(
        const OrbitalState& state
    ) {
        return state.position.cross(state.velocity);
    }
}
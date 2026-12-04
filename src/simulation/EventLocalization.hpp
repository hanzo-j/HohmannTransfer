#pragma once

#include <cmath>
#include <stdexcept>

#include "physics/Integrator.hpp"
#include "physics/CircularOrbit.hpp"

#include "Termination.hpp"

namespace simulation {
    inline double refineClosestApproach(
        const physics::OrbitalState& initialState,

        double initialTime,
        double dt,
        double targetRadius,
        double targetPhase,
        double mu
    ) {
        constexpr double timeTolerance = 1e-6;

        double lower = 0.0;
        double upper = dt;

        while (upper - lower > timeTolerance) {
            const double midpoint = lower + (upper - lower) / 2.0;

            if (midpoint == lower || midpoint == upper) {
                break;
            }

            const physics::OrbitalState spacecraft = physics::rk4Step(
                initialState,
                midpoint,
                mu
            );

            const physics::OrbitalState target = physics::circularOrbitState(
                targetRadius,
                mu,
                targetPhase,
                initialTime + midpoint
            );

            const double eventValue = encounterEventFunction(
                spacecraft,
                target
            );

            if (!std::isfinite(eventValue)) {
                throw std::runtime_error("Invalid encounter event value");
            }

            if (eventValue < 0.0) {
                lower = midpoint;
            } else {
                upper = midpoint;
            }
        }

        return upper;
    }
}
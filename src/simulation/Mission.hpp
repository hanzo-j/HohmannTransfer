#pragma once

#include <cmath>

#include "physics/Constants.hpp"
#include "physics/Hohmann.hpp"
#include "physics/OrbitalState.hpp"

namespace simulation {
    struct MissionParameters {
        double burnMultiplier = 1.0;
        double burnAngle = 0.0;
        double phaseOffset = 0.0;
    };

    inline physics::OrbitalState initialState(
        const physics::HohmannSolution& solution,
        const MissionParameters& parameters
    ) {
        const double burn = solution.deltaV1 * parameters.burnMultiplier;
        
        return {
            {solution.r1, 0.0},
            {
                burn * std::sin(parameters.burnAngle),

                solution.circularVelocity1 + burn * std::cos(parameters.burnAngle)
            }
        };
    }

    inline double targetPhaseAngle(
        const physics::HohmannSolution& solution,
        const MissionParameters& parameters
    ) {
        return solution.phaseAngle + parameters.phaseOffset;
    }
}
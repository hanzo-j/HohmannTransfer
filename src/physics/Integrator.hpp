#pragma once

#include "OrbitalState.hpp"
#include "Gravity.hpp"

namespace physics {
    struct StateDerivative {
        Vector2 dPosition;
        Vector2 dVelocity;
    };

    inline StateDerivative evaluateDerivative(
        const OrbitalState& state, double mu
    ) {
        return {
            state.velocity,
            gravitationalAcceleration(state.position, mu)
        };
    }

    inline OrbitalState advanceState(
        const OrbitalState& state,
        const StateDerivative& derivative,
        double dt
    ) {
        return {
            state.position + derivative.dPosition * dt,
            state.velocity + derivative.dVelocity * dt
        };
    }

    inline OrbitalState rk4Step(
        const OrbitalState& state,
        double dt,
        double mu
    ) {
        const StateDerivative k1 = evaluateDerivative(state, mu);
        const StateDerivative k2 = evaluateDerivative(
            advanceState(state, k1, dt / 2.0), mu
        );
        const StateDerivative k3 = evaluateDerivative(
            advanceState(state, k2, dt / 2.0), mu
        );
        const StateDerivative k4 = evaluateDerivative(
            advanceState(state, k3, dt), mu
        );

        return {
            state.position + (k1.dPosition + k2.dPosition * 2.0 + k3.dPosition * 2.0 + k4.dPosition) * (dt / 6.0),
            state.velocity + (k1.dVelocity + k2.dVelocity * 2.0 + k3.dVelocity * 2.0 + k4.dVelocity) * (dt / 6.0),
        };
    }
}
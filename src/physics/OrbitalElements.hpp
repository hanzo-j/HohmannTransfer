#pragma once

#include <cmath>
#include <optional>
#include <stdexcept>

#include "Constants.hpp"
#include "Gravity.hpp"
#include "OrbitalState.hpp"

namespace physics {
    struct OrbitalElements {
        double specificEnergy;
        double specificAngularMomentum;

        Vector2 eccentricityVector;
        double eccentricity;

        double semiLatusRectum;
        double periapsis;

        std::optional<double> semiMajorAxis;
        std::optional<double> apoapsis;
        std::optional<double> period;
    };

    inline OrbitalElements calculateOrbitalElements(
        const OrbitalState& state,
        double mu
    ) {
        const double r = state.position.norm();
        const double vSquared = state.velocity.normSquared();

        if (!std::isfinite(r) || !std::isfinite(vSquared) || !std::isfinite(mu) || r <= 0.0 || mu <= 0.0) {
            throw std::invalid_argument("Invalid orbital state");
        }

        OrbitalElements result{};

        result.specificEnergy = specificEnergy(state, mu);
        result.specificAngularMomentum = specificAngularMomentum(state);

        const double h = result.specificAngularMomentum;

        if (h == 0.0) {
            throw std::domain_error("Radial trajectories are not supported");
        }

        result.eccentricityVector = (state.position * (vSquared - mu / r) - state.velocity * state.position.dot(state.velocity)) / mu;
        result.eccentricity = result.eccentricityVector.norm();

        result.semiLatusRectum = h * h / mu;
        result.periapsis = result.semiLatusRectum / (1.0 + result.eccentricity);

        const double energyTolerance = 1e-12 * mu / r;

        if (std::abs(result.specificEnergy) > energyTolerance) {
            result.semiMajorAxis = -mu / (2.0 * result.specificEnergy);
        }

        if (result.specificEnergy < -energyTolerance && result.eccentricity < 1.0) {
            result.apoapsis = result.semiLatusRectum / (1.0 - result.eccentricity);

            const double a = result.semiMajorAxis.value();

            result.period = 2.0 * constants::PI * std::sqrt(a * a * a / mu);
        }

        return result;
    }
}
#pragma once

#include <cmath>
#include <stdexcept>

#include "Constants.hpp"
#include "Gravity.hpp"

namespace physics {
    struct HohmannSolution {
        double r1;
        double r2;

        double semiMajorAxis;
        double eccentricity;

        double circularVelocity1;
        double circularVelocity2;

        double transferVelocity1;
        double transferVelocity2;

        double deltaV1;
        double deltaV2;
        double totalDeltaV;

        double transferTime;
        double phaseAngle;
    };

    inline HohmannSolution calculateHohmann(
        double r1, double r2, double mu
    ) {
        if (!std::isfinite(r1) || !std::isfinite(r2) || !std::isfinite(mu) || r1 <= 0.0 || r2 <= 0.0 || mu <= 0.0) {
            throw std::invalid_argument("Orbital radii and mu must be positive and finite");
        }

        HohmannSolution result{};

        result.r1 = r1;
        result.r2 = r2;
        
        result.semiMajorAxis = (r1 + r2) / 2.0;
        result.eccentricity = std::abs(r2 - r1) / (r1 + r2);

        const double a = result.semiMajorAxis;

        result.circularVelocity1 = circularVelocity(r1, mu);
        result.circularVelocity2 = circularVelocity(r2, mu);

        result.transferVelocity1 = std::sqrt(mu * (2.0 / r1 - 1.0 / a));
        result.transferVelocity2 = std::sqrt(mu * (2.0 / r2 - 1.0 / a));

        result.deltaV1 = result.transferVelocity1 - result.circularVelocity1;
        result.deltaV2 = result.circularVelocity2 - result.transferVelocity2;

        result.totalDeltaV = std::abs(result.deltaV1) + std::abs(result.deltaV2);

        result.transferTime = constants::PI * std::sqrt(a * a * a / mu);

        const double n2 = std::sqrt(mu / (r2 * r2 * r2));

        result.phaseAngle = std::remainder(
            constants::PI - n2 * result.transferTime, 2.0 * constants::PI
        );

        return result;
    }
}
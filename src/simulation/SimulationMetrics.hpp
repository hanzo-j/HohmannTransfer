#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

#include "physics/OrbitalState.hpp"
#include "physics/Gravity.hpp"

namespace simulation {
    struct SimulationMetrics {
        double elapsedTime = 0.0;

        double distanceToTarget = 0.0;
        double relativeVelocity = 0.0;

        double minimumDistance = std::numeric_limits<double>::infinity();

        double closestApproachTime = 0.0;
        double closestApproachVelocity = 0.0;

        double maxAbsoluteEnergyError = 0.0;
        double maxAbsoluteMomentumError = 0.0;

        std::optional<double> maxRelativeEnergyError;
        std::optional<double> maxRelativeMomentumError;
    };

    class MetricsTracker {
        private:
            double mu;

            double initialEnergy;
            double initialMomentum;

            SimulationMetrics metrics{};

        public:
            MetricsTracker(
                const physics::OrbitalState& initialState,
                const physics::OrbitalState& initialTarget,
                double gravitationalParameter
            )
                : mu(gravitationalParameter),
                initialEnergy(
                    physics::specificEnergy(initialState, mu)
                ),
                initialMomentum(
                    physics::specificAngularMomentum(initialState)
                )
            {
                const double r = initialState.position.norm();

                const double energyTolerance = 1e-12 * mu / r;
                const double momentumTolerance = 1e-12 * std::sqrt(mu * r);

                if (std::abs(initialEnergy) > energyTolerance) {
                    metrics.maxRelativeEnergyError = 0.0;
                }

                if (std::abs(initialMomentum) > momentumTolerance) {
                    metrics.maxRelativeMomentumError = 0.0;
                }

                update(initialState, initialTarget, 0.0);
            }
        
        void update(
            const physics::OrbitalState& spacecraft,
            const physics::OrbitalState& target,
            double time
        ) {
            metrics.elapsedTime = time;

            const physics::Vector2 relativePosition = spacecraft.position - target.position;
            const physics::Vector2 relativeVelocity = spacecraft.velocity - target.velocity;

            metrics.distanceToTarget = relativePosition.norm();
            metrics.relativeVelocity = relativeVelocity.norm();

            if (metrics.distanceToTarget < metrics.minimumDistance) {
                metrics.minimumDistance = metrics.distanceToTarget;

                metrics.closestApproachTime = time;
                metrics.closestApproachVelocity = metrics.relativeVelocity;
            }

            const double energy = physics::specificEnergy(spacecraft, mu);
            const double momentum = physics::specificAngularMomentum(spacecraft);
            const double energyError = std::abs(energy - initialEnergy);
            const double momentumError = std::abs(momentum - initialMomentum);

            metrics.maxAbsoluteEnergyError = std::max(metrics.maxAbsoluteEnergyError, energyError);
            metrics.maxAbsoluteMomentumError = std::max(metrics.maxAbsoluteMomentumError, momentumError);

            if (metrics.maxRelativeEnergyError.has_value()) {
                const double relativeError = energyError / std::abs(initialEnergy);

                metrics.maxRelativeEnergyError = std::max(metrics.maxRelativeEnergyError.value(), relativeError);
            }

            if (metrics.maxRelativeMomentumError.has_value()) {
                const double relativeError = momentumError / std::abs(initialMomentum);

                metrics.maxRelativeMomentumError = std::max(metrics.maxRelativeMomentumError.value(), relativeError);
            }
        }

        const SimulationMetrics& getMetrics() const {
            return metrics;
        }
    };
}
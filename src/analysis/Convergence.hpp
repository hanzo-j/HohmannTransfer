#pragma once

#include <cmath>
#include <cstddef>
#include <iostream>
#include <optional>

#include "physics/Constants.hpp"
#include "physics/Vector2.hpp"

#include "CSVExporter.hpp"
#include "Experiment.hpp"

namespace analysis {
    inline std::optional<double> observedOrder(
        const std::optional<double>& previousError,
        double currentError
    ) {
        if (!previousError.has_value() || *previousError <= 0.0 || currentError <= 0.0 || !std::isfinite(*previousError) || !std::isfinite(currentError)) {
            return std::nullopt;
        }

        return std::log2(*previousError) - std::log2(currentError);
    }

    inline void runConvergenceExperiment() {
        using namespace physics::constants;

        CSVExporter csv(
            "data/convergence/earth_mars.csv"
        );

        simulation::SimulationConfig config{};

        config.r1 = AU;
        config.r2 = 1.524 * AU;
        config.mu = MU_SUN;

        config.parameters = {};

        config.termination.mode = simulation::TerminationMode::Nominal;

        constexpr double initialStep = 2.0 * DAY;
        constexpr std::size_t trialCount = 14;

        csv.writeRow(
            "trial",
            "time_step_s",
            "time_step_hours",
            "step_count",
            "elapsed_time_days",

            "position_error_km",
            "velocity_error_km_s",

            "observed_position_order",
            "observed_velocity_order",

            "max_relative_energy_error",
            "max_relative_momentum_error",

            "final_separation_km"
        );

        std::optional<double> previousPositionError;
        std::optional<double> previousVelocityError;

        for (std::size_t i = 0; i < trialCount; ++i) {
            config.timeStep = std::ldexp(
                initialStep,
                -static_cast<int>(i)
            );

            std::cout
                << "Convergence trial "
                << i + 1 << "/" << trialCount
                << " | dt = "
                << config.timeStep
                << " s\n";

            const auto result = runExperiment(config);

            const physics::Vector2 exactPosition{
                -result.solution.r2,
                0.0
            };

            const physics::Vector2 exactVelocity{
                0.0,
                -result.solution.transferVelocity2
            };

            const double positionError = (
                result.finalSpacecraft.position - exactPosition
            ).norm();

            const double velocityError = (
                result.finalSpacecraft.velocity - exactVelocity
            ).norm();

            const auto positionOrder = observedOrder(
                previousPositionError,
                positionError
            );

            const auto velocityOrder = observedOrder(
                previousVelocityError,
                velocityError
            );

            csv.writeRow(
                i + 1,

                config.timeStep,
                config.timeStep / 3600.0,
                result.stepCount,
                result.metrics.elapsedTime / DAY,

                positionError / KM,
                velocityError / KM,

                positionOrder,
                velocityOrder,

                result.metrics.maxRelativeEnergyError,
                result.metrics.maxRelativeMomentumError,

                result.metrics.distanceToTarget / KM

            );

            previousPositionError = positionError;
            previousVelocityError = velocityError;
        }

        csv.close();

        std::cout
            << "Convergence experiment completed.\n"
            << "Results: data/convergence/earth_mars.csv\n";
    }
}
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>

#include "physics/Constants.hpp"
#include "physics/PlanetPresets.hpp"
#include "physics/Vector2.hpp"

#include "CSVExporter.hpp"
#include "Experiment.hpp"

namespace analysis {
    inline void runPlanetaryComparison() {
        using namespace physics::constants;

        CSVExporter csv(
            "data/planetary/all_transfers.csv"
        );

        simulation::SimulationConfig baseline{};

        baseline.mu = MU_SUN;
        baseline.timeStep = DAY / 24.0;
        baseline.parameters = {};

        baseline.termination.mode = simulation::TerminationMode::Nominal;

        csv.writeRow(
            "departure",
            "destination",
            "transfer_type",

            "departure_radius_AU",
            "destination_radius_AU",
            "radius_ratio",

            "semi_major_axis_AU",
            "eccentricity",

            "departure_circular_velocity_km_s",
            "destination_circular_velocity_km_s",

            "departure_delta_v_km_s",
            "arrival_delta_v_km_s",
            "total_delta_v_km_s",

            "phase_angle_deg",
            "analytical_transfer_time_days",
            "numerical_elapsed_time_days",

            "time_step_s",
            "normalized_time_step",
            "step_count",

            "position_error_km",
            "relative_position_error",

            "velocity_error_km_s",
            "relative_velocity_error",

            "final_separation_km",
            "encounter_relative_velocity_km_s",

            "max_relative_energy_error",
            "max_relative_momentum_error",

            "termination_reason"
        );

        constexpr std::size_t planetCount = physics::planets.size();

        constexpr std::size_t totalTransfers = planetCount * (planetCount - 1);

        std::size_t completed = 0;

        for (std::size_t i = 0; i < planetCount; ++i) {
            for (std::size_t j = 0; j < planetCount; ++j) {
                if (i == j) {
                    continue;
                }

                const auto& departure = physics::planets[i];
                const auto& destination = physics::planets[j];

                auto config = baseline;

                config.r1 = departure.orbitalRadius;
                config.r2 = destination.orbitalRadius;

                std::cout
                    << "Planetary transfer: "
                    << completed + 1
                    << "/" << totalTransfers

                    << " | "
                    << departure.name
                    << " -> "
                    << destination.name

                    << '\n';

                const auto result = runExperiment(config);

                const auto& solution = result.solution;
                const auto& metrics = result.metrics;

                const physics::Vector2 exactPosition{
                    -solution.r2,
                    0.0
                };

                const physics::Vector2 exactVelocity{
                    0.0,
                    -solution.transferVelocity2
                };

                const double positionError = (
                    result.finalSpacecraft.position - exactPosition
                ).norm();

                const double velocityError = (
                    result.finalSpacecraft.velocity - exactVelocity
                ).norm();

                const double relativePositionError = positionError / solution.r2;
                const double relativeVelocityError = velocityError / solution.transferVelocity2;

                const double periapsis = std::min(solution.r1, solution.r2);

                const double normalizedTimeStep = config.timeStep * std::sqrt(config.mu / (periapsis * periapsis * periapsis));

                csv.writeRow(
                    departure.name,
                    destination.name,

                    config.r2 > config.r1 ? "Outward" : "Inward",

                    config.r1 / AU,
                    config.r2 / AU,
                    config.r2 / config.r1,

                    solution.semiMajorAxis / AU,
                    solution.eccentricity,

                    solution.circularVelocity1 / KM,
                    solution.circularVelocity2 / KM,

                    solution.deltaV1 / KM,
                    solution.deltaV2 / KM,
                    solution.totalDeltaV / KM,

                    std::remainder(solution.phaseAngle, 2.0 * PI) * RAD_TO_DEG,

                    solution.transferTime / DAY,
                    metrics.elapsedTime / DAY,

                    config.timeStep,
                    normalizedTimeStep,
                    result.stepCount,

                    positionError / KM,
                    relativePositionError,

                    velocityError / KM,
                    relativeVelocityError,

                    metrics.distanceToTarget / KM,
                    metrics.relativeVelocity / KM,

                    metrics.maxRelativeEnergyError,
                    metrics.maxRelativeMomentumError,

                    simulation::terminationReasonToString(
                        result.terminationReason
                    )
                );

                ++completed;
            }
        }

        csv.close();

        std::cout
            << "Planetary comparison completed.\n"
            << "Total transfers: "
            << completed << '\n'
            << "Results: data/planetary/all_transfers.csv\n";
    }
}
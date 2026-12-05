#pragma once

#include <iostream>

#include "physics/Constants.hpp"

#include "CSVExporter.hpp"
#include "Experiment.hpp"

namespace analysis {
    inline void runCoupledBurnExperiment() {
        using namespace physics::constants;

        CSVExporter csv(
            "data/sensitivity/coupled_burn.csv"
        );

        simulation::SimulationConfig baseline{};

        baseline.r1 = AU;
        baseline.r2 = 1.524 * AU;
        baseline.mu = MU_SUN;
        baseline.timeStep = DAY / 24.0;

        baseline.parameters = {};

        baseline.termination.mode = simulation::TerminationMode::Nominal;

        constexpr int minBurn = 80;
        constexpr int maxBurn = 120;

        constexpr int minAngle = -30;
        constexpr int maxAngle = 30;

        constexpr int burnCount = maxBurn - minBurn + 1;
        constexpr int angleCount = maxAngle - minAngle + 1;

        constexpr int totalConfigurations = burnCount * angleCount;

        csv.writeRow(
            "burn_percent",
            "burn_angle_deg",
            "burn_multiplier",
            "phase_offset_deg",
            "time_step_s",

            "eccentricity",

            "nominal_time_days",
            "nominal_separation_km",
            "nominal_relative_velocity_km_s",
            "nominal_minimum_separation_km",

            "search_limit_days",
            "search_elapsed_time_days",
            "search_final_separation_km",
            "search_final_relative_velocity_km_s",

            "search_minimum_separation_km",
            "search_minimum_time_days",
            "search_minimum_relative_velocity_km_s",

            "nominal_max_relative_energy_error",
            "search_max_relative_energy_error",

            "nominal_step_count",
            "search_step_count",

            "search_termination_reason"
        );

        int completed = 0;

        for (int burn = minBurn; burn <= maxBurn; ++burn) {
            for (int angle = minAngle; angle <= maxAngle; ++angle) {
                auto config = baseline;

                config.parameters.burnMultiplier = burn / 100.0;
                config.parameters.burnAngle = angle * DEG_TO_RAD;

                const auto nominal = runExperiment(config);

                auto searchConfig = config;

                searchConfig.termination.mode = simulation::TerminationMode::ClosestApproach;
                searchConfig.termination.searchLimit = 2.0 * nominal.solution.transferTime;

                const auto search = runExperiment(searchConfig);

                const auto& nm = nominal.metrics;
                const auto& sm = search.metrics;

                csv.writeRow(
                    burn,
                    angle,
                    config.parameters.burnMultiplier,
                    config.parameters.phaseOffset * RAD_TO_DEG,
                    config.timeStep,

                    nominal.orbitalElements.eccentricity,

                    nm.elapsedTime / DAY,
                    nm.distanceToTarget / KM,
                    nm.relativeVelocity / KM,
                    nm.minimumDistance / KM,

                    searchConfig.termination.searchLimit / DAY,
                    sm.elapsedTime / DAY,
                    sm.distanceToTarget / KM,
                    sm.relativeVelocity / KM,

                    sm.minimumDistance / KM,
                    sm.closestApproachTime / DAY,
                    sm.closestApproachVelocity / KM,

                    nm.maxRelativeEnergyError,
                    sm.maxRelativeEnergyError,

                    nominal.stepCount,
                    search.stepCount,

                    simulation::terminationReasonToString(
                        search.terminationReason
                    )
                );

                ++completed;
            }

            const double progress = 100.0 * completed / totalConfigurations;

            std::cout
                << "Coupled sweep | Burn: "
                << burn << "%"
                
                << " | Configurations: "
                << completed << "/"
                << totalConfigurations

                << " | "
                << progress << " percent complete\n";
        }

        csv.close();

        std::cout
            << "Coupled sensitivity experiment completed.\n"
            << "Total configurations: "
            << completed << '\n'
            << "Results: data/sensitivity/coupled_burn/csv\n";
    }
}
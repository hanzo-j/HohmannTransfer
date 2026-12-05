#pragma once

#include <iostream>
#include <optional>

#include "physics/Constants.hpp"

#include "CSVExporter.hpp"
#include "Experiment.hpp"

namespace analysis {
    template <typename Configure>
    inline void runSensitivitySweep(
        const char* outputPath,
        const char* variableName,
        int first,
        int last,
        Configure configure
    ) {
        using namespace physics::constants;

        CSVExporter csv(outputPath);

        simulation::SimulationConfig baseline{};

        baseline.r1 = AU;
        baseline.r2 = 1.524 * AU;
        baseline.mu = MU_SUN;
        baseline.timeStep = DAY / 24.0;

        baseline.parameters = {};

        baseline.termination.mode = simulation::TerminationMode::Nominal;

        csv.writeRow(
            variableName,

            "burn_multiplier",
            "burn_angle_deg",
            "phase_offset_deg",

            "semi_major_axis_AU",
            "eccentricity",
            "periapsis_AU",
            "apoapsis_AU",

            "nominal_time_days",
            "nominal_separation_km",
            "nominal_relative_velocity_km_s",

            "search_limit_days",
            "search_elapsed_time_days",
            "search_minimum_separation_km",
            "search_minimum_time_days",
            "search_minimum_relative_velocity_km_s",

            "nominal_max_relative_energy_error",
            "search_max_relative_energy_error",

            "search_termination_reason"
        );

        auto optionalAU = [](std::optional<double> value) {
            if (value.has_value()) {
                *value /= AU;
            }

            return value;
        };

        for (int i = first; i <= last; ++i) {
            auto config = baseline;

            configure(config.parameters, i);

            const auto nominal = runExperiment(config);

            auto searchConfig = config;

            searchConfig.termination.mode = simulation::TerminationMode::ClosestApproach;
            searchConfig.termination.searchLimit = 2.0 * nominal.solution.transferTime;

            const auto search = runExperiment(searchConfig);

            const auto& elements = nominal.orbitalElements;

            const auto& nm = nominal.metrics;
            const auto& sm = search.metrics;

            csv.writeRow(
                i,

                config.parameters.burnMultiplier,
                config.parameters.burnAngle * RAD_TO_DEG,
                config.parameters.phaseOffset * RAD_TO_DEG,

                optionalAU(elements.semiMajorAxis),
                elements.eccentricity,
                elements.periapsis / AU,
                optionalAU(elements.apoapsis),

                nm.elapsedTime / DAY,
                nm.distanceToTarget / KM,
                nm.relativeVelocity / KM,

                searchConfig.termination.searchLimit / DAY,
                sm.elapsedTime / DAY,
                sm.minimumDistance / KM,
                sm.closestApproachTime / DAY,
                sm.closestApproachVelocity / KM,

                nm.maxRelativeEnergyError,
                sm.maxRelativeEnergyError,

                simulation::terminationReasonToString(
                    search.terminationReason
                )
            );
        }

        csv.close();

        std::cout
            << "Sensitivity sweep completed: "
            << variableName
            << " | "
            << last - first + 1
            << " configurations\n"

            << "Results: "
            << outputPath
            << '\n';
    }

    inline void runBurnMagnitudeExperiment() {
        runSensitivitySweep(
            "data/sensitivity/burn_magnitude.csv",
            "burn_percent",

            80,
            120,

            [](simulation::MissionParameters& parameters, int percent) {
                parameters.burnMultiplier = percent / 100.0;
            }
        );
    }

    inline void runBurnAngleExperiment() {
        runSensitivitySweep(
            "data/sensitivity/burn_angle.csv",
            "angle_deg",

            -30,
            30,

            [](simulation::MissionParameters& parameters, int degrees) {
                parameters.burnAngle = degrees * physics::constants::DEG_TO_RAD;
            }
        );
    }

    inline void runPhaseOffsetExperiment() {
        runSensitivitySweep(
            "data/sensitivity/phase_offset.csv",
            "offset_deg",

            -30,
            30,

            [](simulation::MissionParameters& parameters, int degrees) {
                parameters.phaseOffset = degrees * physics::constants::DEG_TO_RAD;
            }
        );
    }
}
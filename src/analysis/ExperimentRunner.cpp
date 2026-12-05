#include <iostream>
#include <exception>

#include "physics/Constants.hpp"

#include "analysis/CSVExporter.hpp"
#include "analysis/Experiment.hpp"
#include "analysis/Convergence.hpp"
#include "analysis/Sensitivity.hpp"
#include "analysis/CoupledSensitivity.hpp"
#include "analysis/PlanetaryComparison.hpp"

namespace {
    using namespace physics::constants;

    void writeHeader(analysis::CSVExporter& csv) {
        csv.writeRow(
            "trial",

            "departure_radius_AU",
            "destination_radius_AU",
            "time_step_s",

            "burn_multiplier",
            "burn_angle_deg",
            "phase_offset_deg",

            "step_count",
            "elapsed_time_days",

            "final_separation_km",
            "minimum_separation_km",
            "closest_approach_time_days",

            "final_relative_velocity_km_s",
            "closest_approach_velocity_km_s",
            
            "max_relative_energy_error",
            "max_relative_momentum_error",

            "termination_reason"
        );
    }

    void writeResult(
        analysis::CSVExporter& csv,
        const char* trial,
        const analysis::ExperimentResult& result
    ) {
        const auto& config = result.config;
        const auto& parameters = config.parameters;
        const auto& metrics = result.metrics;

        csv.writeRow(
            trial,

            config.r1 / AU,
            config.r2 / AU,
            config.timeStep,

            parameters.burnMultiplier,
            parameters.burnAngle * RAD_TO_DEG,
            parameters.phaseOffset * RAD_TO_DEG,

            result.stepCount,
            metrics.elapsedTime / DAY,

            metrics.distanceToTarget / KM,
            metrics.minimumDistance / KM,
            metrics.closestApproachTime / DAY,

            metrics.relativeVelocity / KM,
            metrics.closestApproachVelocity / KM,

            metrics.maxRelativeEnergyError,
            metrics.maxRelativeMomentumError,

            simulation::terminationReasonToString(
                result.terminationReason
            )
        );
    }
}

int main() {
    try {
        analysis::CSVExporter csv(
            "data/validation/baseline.csv"
        );

        writeHeader(csv);

        simulation::SimulationConfig config{};

        config.r1 = AU;
        config.r2 = 1.524 * AU;
        config.mu = MU_SUN;
        config.timeStep = DAY / 24.0;

        std::cout << "Running nominal experiment...\n";

        const auto nominal = analysis::runExperiment(config);

        writeResult(
            csv,
            "Nominal",
            nominal
        );

        std::cout << "Running underburn experiment...\n";

        auto perturbedConfig = config;

        perturbedConfig.parameters.burnMultiplier = 0.9;
        perturbedConfig.termination.mode = simulation::TerminationMode::ClosestApproach;

        const auto perturbed = analysis::runExperiment(perturbedConfig);

        writeResult(
            csv,
            "90 percent underburn",
            perturbed
        );

        csv.close();

        std::cout << "Experiments completed successfully.\n" << "Results: data/validation/baseline.csv\n";
        
        analysis::runConvergenceExperiment();

        // Single-variable sensitivity experiments
        analysis::runBurnMagnitudeExperiment();
        analysis::runBurnAngleExperiment();
        analysis::runPhaseOffsetExperiment();

        analysis::runCoupledBurnExperiment();

        analysis::runPlanetaryComparison();

        return 0;
    }

    catch (const std::exception& error) {
        std::cerr << "Experiment failed: " << error.what() << '\n';

        return 1;
    }
}
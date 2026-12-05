#pragma once

#include <cstddef>
#include <stdexcept>

#include "physics/OrbitalState.hpp"
#include "physics/OrbitalElements.hpp"
#include "physics/Hohmann.hpp"

#include "simulation/Simulation.hpp"
#include "simulation/SimulationMetrics.hpp"
#include "simulation/Termination.hpp"

namespace analysis {
    struct ExperimentResult {

        simulation::SimulationConfig config;

        physics::HohmannSolution solution;

        physics::OrbitalState finalSpacecraft;
        physics::OrbitalState finalTarget;

        physics::OrbitalElements orbitalElements;

        simulation::SimulationMetrics metrics;

        simulation::TerminationReason terminationReason;

        std::size_t stepCount;

    };

    inline ExperimentResult runExperiment(
        const simulation::SimulationConfig& config,
        std::size_t maxSteps = 10'000'000
    ) {
        if (maxSteps == 0) {
            throw std::invalid_argument("Maximum step count must be positive");
        }

        simulation::Simulation sim(config);

        if (!sim.getTimeLimit().has_value()) {
            throw std::invalid_argument("An experiment requires a finite time limit");
        }

        std::size_t stepCount = 0;

        while (!sim.isFinished()) {
            if (stepCount >= maxSteps) {
                throw std::runtime_error("Experiment exceeded maximum step count");
            }

            if (!sim.step()) {
                throw std::runtime_error("Simulation failed to advance");
            }

            ++stepCount;
        }

        return ExperimentResult{
            sim.getConfig(),
            sim.getSolution(),

            sim.getSpacecraft(),
            sim.getTarget(),
 
            sim.getOrbitalElements(),
            sim.getMetrics(),

            sim.getTerminationReason(),

            stepCount
        };
    }
}
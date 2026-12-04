#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "physics/Constants.hpp"
#include "physics/Hohmann.hpp"
#include "physics/Integrator.hpp"
#include "physics/CircularOrbit.hpp"
#include "physics/OrbitalElements.hpp"

#include "Mission.hpp"
#include "SimulationMetrics.hpp"

#include <optional>
#include "Termination.hpp"

#include "EventLocalization.hpp"

namespace simulation {

    struct SimulationConfig {

        double r1 = physics::constants::AU;
        double r2 = 1.524 * physics::constants::AU;

        double mu = physics::constants::MU_SUN;

        double timeStep = physics::constants::DAY / 24.0;

        MissionParameters parameters{};

        TerminationConfig termination{};

    };

    class Simulation {

    private:
        SimulationConfig config;

        physics::HohmannSolution solution;

        std::optional<double> timeLimit;

        TerminationReason terminationReason = TerminationReason::None;

        physics::OrbitalState spacecraft;
        physics::OrbitalState target;

        double elapsedTime = 0.0;

        MetricsTracker tracker;

        static SimulationConfig validateConfig(
            const SimulationConfig& config
        ) {
            if (!std::isfinite(config.timeStep) || config.timeStep <= 0.0) {
                throw std::invalid_argument("Invalid integration time step");
            }

            const auto& parameters = config.parameters;

            if (!std::isfinite(parameters.burnMultiplier) || 
                !std::isfinite(parameters.burnAngle) || 
                !std::isfinite(parameters.phaseOffset) || 
                parameters.burnMultiplier < 0.0) {
                
                throw std::invalid_argument("Invalid mission parameters");
            }

            return config;
        }

    public:
        explicit Simulation(
            const SimulationConfig& configuration
        )
            : config(validateConfig(configuration)),

            solution(physics::calculateHohmann(
                config.r1,
                config.r2,
                config.mu
            )),

            timeLimit(simulation::getTimeLimit(
                config.termination,
                solution.transferTime
            )),

            spacecraft(initialState(
                solution,
                config.parameters
            )),

            target(physics::circularOrbitState(
                config.r2,
                config.mu,
                targetPhaseAngle(
                    solution,
                    config.parameters
                ),
                0.0
            )),

            tracker(
                spacecraft,
                target,
                config.mu
            )
        {

        }

        bool isFinished() const {
            return terminationReason != TerminationReason::None;
        }

        bool step() {
            if (isFinished()) {
                return false;
            }

            // Determine integration step.
            double dt = config.timeStep;

            if (timeLimit.has_value()) {

                dt = std::min(
                    dt,
                    timeLimit.value() - elapsedTime
                );

            }

            double nextTime = elapsedTime + dt;

            if (timeLimit.has_value() &&
                dt == timeLimit.value() - elapsedTime) {

                nextTime = timeLimit.value();

            }

            if (!std::isfinite(nextTime) ||
                nextTime <= elapsedTime) {

                throw std::runtime_error(
                    "Invalid numerical time progression"
                );

            }

            const double phase = targetPhaseAngle(
                solution,
                config.parameters
            );

            // Calculate candidate spacecraft state.
            auto nextSpacecraft = physics::rk4Step(
                spacecraft,
                dt,
                config.mu
            );

            // Calculate candidate planetary state.
            auto nextTarget = physics::circularOrbitState(
                config.r2,
                config.mu,
                phase,
                nextTime
            );

            bool encounterDetected = false;

            // Check for a bracketed closest-approach event.
            if (config.termination.mode ==
                TerminationMode::ClosestApproach) {

                const double previousEventValue =
                    encounterEventFunction(
                        spacecraft,
                        target
                    );

                const double currentEventValue =
                    encounterEventFunction(
                        nextSpacecraft,
                        nextTarget
                    );

                if (closestApproachDetected(
                    previousEventValue,
                    currentEventValue
                )) {

                    // Refine the final integration interval.
                    const double refinedDt =
                        refineClosestApproach(
                            spacecraft,
                            elapsedTime,
                            dt,
                            config.r2,
                            phase,
                            config.mu
                        );

                    if (refinedDt < dt) {

                        dt = refinedDt;
                        nextTime = elapsedTime + dt;

                        nextSpacecraft = physics::rk4Step(
                            spacecraft,
                            dt,
                            config.mu
                        );

                        nextTarget =
                            physics::circularOrbitState(
                                config.r2,
                                config.mu,
                                phase,
                                nextTime
                            );

                    }

                    encounterDetected = true;

                }

            }

            // Commit the accepted state.
            spacecraft = nextSpacecraft;
            target = nextTarget;
            elapsedTime = nextTime;

            // Record accepted measurements only.
            tracker.update(
                spacecraft,
                target,
                elapsedTime
            );

            // Determine termination reason.
            if (encounterDetected) {

                terminationReason =
                    TerminationReason::ClosestApproachDetected;

            }

            if (terminationReason == TerminationReason::None &&
                timeLimit.has_value() &&
                elapsedTime >= timeLimit.value()) {

                terminationReason =
                    timeLimitReason(config.termination.mode);

            }

            return true;

        }

        double getElapsedTime() const {
            return elapsedTime;
        }

        const SimulationConfig& getConfig() const {
            return config;
        }

        const physics::HohmannSolution& getSolution() const {
            return solution;
        }

        const physics::OrbitalState& getSpacecraft() const {
            return spacecraft;
        }

        const physics::OrbitalState& getTarget() const {
            return target;
        }

        const SimulationMetrics& getMetrics() const {
            return tracker.getMetrics();
        }

        physics::OrbitalElements getOrbitalElements() const {
            return physics::calculateOrbitalElements(
                spacecraft,
                config.mu
            );
        }

        TerminationReason getTerminationReason() const {
            return terminationReason;
        }

        std::optional<double> getTimeLimit() const {
            return timeLimit;
        }
    };
}
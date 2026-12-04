#include <iostream>
#include <iomanip>

#include "physics/Constants.hpp"
#include "physics/Hohmann.hpp"
#include "physics/OrbitalElements.hpp"

#include <algorithm>
#include "physics/Integrator.hpp"

#include "physics/CircularOrbit.hpp"
#include "simulation/SimulationMetrics.hpp"

#include "simulation/Simulation.hpp"

int main() {

    using namespace physics;
    using namespace physics::constants;

    // Earth-to-Mars transfer
    const double r1 = 1.000 * AU;
    const double r2 = 1.524 * AU;

    const HohmannSolution solution =
        calculateHohmann(r1, r2, MU_SUN);

    std::cout << std::fixed << std::setprecision(4);

    std::cout << "HOHMANN TRANSFER SIMULATOR\n";
    std::cout << "==========================\n\n";

    std::cout << "Mission: Earth -> Mars\n\n";

    std::cout << "ORBITAL GEOMETRY\n";
    std::cout << "Departure radius: "
              << solution.r1 / AU << " AU\n";

    std::cout << "Destination radius: "
              << solution.r2 / AU << " AU\n";

    std::cout << "Semi-major axis: "
              << solution.semiMajorAxis / AU << " AU\n";

    std::cout << "Eccentricity: "
              << solution.eccentricity << "\n\n";

    std::cout << "VELOCITIES\n";
    std::cout << "Initial circular velocity: "
              << solution.circularVelocity1 / KM << " km/s\n";

    std::cout << "Departure transfer velocity: "
              << solution.transferVelocity1 / KM << " km/s\n";

    std::cout << "Arrival transfer velocity: "
              << solution.transferVelocity2 / KM << " km/s\n";

    std::cout << "Final circular velocity: "
              << solution.circularVelocity2 / KM << " km/s\n\n";

    std::cout << "MANEUVER REQUIREMENTS\n";
    std::cout << "Departure delta-v: "
              << solution.deltaV1 / KM << " km/s\n";

    std::cout << "Arrival delta-v: "
              << solution.deltaV2 / KM << " km/s\n";

    std::cout << "Total delta-v: "
              << solution.totalDeltaV / KM << " km/s\n\n";

    std::cout << "TRANSFER CONDITIONS\n";
    std::cout << "Transfer duration: "
              << solution.transferTime / DAY << " days\n";

    std::cout << "Required phase angle: "
              << solution.phaseAngle * RAD_TO_DEG << " deg\n";

        // Initialize spacecraft immediately after departure burn.
    OrbitalState state{
        {r1, 0.0},
        {0.0, solution.transferVelocity1}
    };

    const OrbitalState initialMars = circularOrbitState(
        r2,
        MU_SUN,
        solution.phaseAngle,
        0.0
    );

    simulation::MetricsTracker tracker{
        state,
        initialMars,
        MU_SUN
    };

    const OrbitalElements elements = calculateOrbitalElements(state, MU_SUN);

    std::cout << "\nORBITAL ELEMENTS\n";
    std::cout << "Eccentricity: " << elements.eccentricity << "\n";
    std::cout << "Semi-major axis: " << elements.semiMajorAxis.value() / AU << " AU\n";
    std::cout << "Periapsis: " << elements.periapsis / AU << " AU\n";
    std::cout << "Apoapsis: " << elements.apoapsis.value() / AU << " AU\n";
    std::cout << "Orbital period: " << elements.period.value() / DAY << " days\n";

    const double initialEnergy =
        specificEnergy(state, MU_SUN);

    // Numerical integration parameters.
    const double timeStep = DAY / 24.0;
    double elapsedTime = 0.0;
    int steps = 0;

    // Propagate for the analytical transfer duration.
    while (elapsedTime < solution.transferTime) {

        const double dt = std::min(
            timeStep,
            solution.transferTime - elapsedTime
        );

        state = rk4Step(state, dt, MU_SUN);

        elapsedTime += dt;
        ++steps;

        const OrbitalState mars = circularOrbitState(
            r2,
            MU_SUN,
            solution.phaseAngle,
            elapsedTime
        );

        tracker.update(state, mars, elapsedTime);
    }

    // Expected analytical arrival position.
    const Vector2 expectedPosition{-r2, 0.0};

    const double positionError =
        (state.position - expectedPosition).norm();

    const double finalEnergy =
        specificEnergy(state, MU_SUN);

    const double relativeEnergyError =
        std::abs(
            (finalEnergy - initialEnergy) / initialEnergy
        );

    std::cout << "\nNUMERICAL SIMULATION (RK4)\n";
    std::cout << "Integration steps: " << steps << "\n";

    std::cout << "Final X: "
              << state.position.x / AU << " AU\n";

    std::cout << "Final Y: "
              << state.position.y / AU << " AU\n";

    std::cout << "Final speed: "
              << state.velocity.norm() / KM << " km/s\n";

    std::cout << std::scientific << std::setprecision(10);

    std::cout << "Position error: "
          << positionError / KM << " km\n";

    std::cout << "Relative energy error: "
          << relativeEnergyError << "\n";

    const auto& metrics = tracker.getMetrics();

    std::cout << "\nSIMULATION METRICS\n";

    std::cout << std::scientific << std::setprecision(10);

    std::cout << "Final target separation: "
            << metrics.distanceToTarget / KM
            << " km\n";

    std::cout << "Minimum target separation: "
            << metrics.minimumDistance / KM
            << " km\n";

    std::cout << std::fixed << std::setprecision(4);

    std::cout << "Closest approach time: "
            << metrics.closestApproachTime / DAY
            << " days\n";

    std::cout << "Relative velocity at closest approach: "
            << metrics.closestApproachVelocity / KM
            << " km/s\n";

    std::cout << std::scientific << std::setprecision(10);

    if (metrics.maxRelativeEnergyError.has_value()) {

        std::cout << "Maximum relative energy error: "
                << metrics.maxRelativeEnergyError.value()
                << "\n";
    }

    if (metrics.maxRelativeMomentumError.has_value()) {

        std::cout << "Maximum relative angular momentum error: "
                << metrics.maxRelativeMomentumError.value()
                << "\n";
    }

    simulation::SimulationConfig config{};

    config.termination.mode = simulation::TerminationMode::ClosestApproach;

    simulation::Simulation sim(config);

    int simulationSteps = 0;

    while (sim.step()) {
        ++simulationSteps;
    }

    const auto& result = sim.getMetrics();

    std::cout << "\nSIMULATION ENGINE TEST\n";

    std::cout << "Integration steps: "
              << simulationSteps << "\n";

    std::cout << std::fixed << std::setprecision(4);

    std::cout << "Elapsed time: "
              << sim.getElapsedTime() / DAY
              << " days\n";

    std::cout << std::scientific
              << std::setprecision(10);

    std::cout << "Final target separation: "
              << result.distanceToTarget / KM
              << " km\n";

    std::cout << "Maximum relative energy error: "
              << result.maxRelativeEnergyError.value()
              << "\n";

    std::cout << "Maximum relative momentum error: "
              << result.maxRelativeMomentumError.value()
              << "\n";

    std::cout << "Minimum target separation: "
          << result.minimumDistance / KM
          << " km\n";

    std::cout << std::fixed << std::setprecision(6);

    std::cout << "Closest approach time: "
            << result.closestApproachTime / DAY
            << " days\n";

    std::cout << "Termination reason: "
          << simulation::terminationReasonToString(
              sim.getTerminationReason()
          )
          << "\n";

    std::cout << std::fixed << std::setprecision(10);

    std::cout << "Closest approach time: "
          << result.closestApproachTime / DAY
          << " days\n";

    return 0;
}
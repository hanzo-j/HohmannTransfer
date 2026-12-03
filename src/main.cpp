#include <iostream>
#include <iomanip>

#include "physics/Constants.hpp"
#include "physics/Hohmann.hpp"

#include <algorithm>
#include "physics/Integrator.hpp"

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

    return 0;
}
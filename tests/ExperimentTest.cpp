#include <iostream>
#include <iomanip>

#include "analysis/Experiment.hpp"
#include "physics/Constants.hpp"

int main() {

    using namespace physics::constants;

    simulation::SimulationConfig config{};

    config.r1 = AU;
    config.r2 = 1.524 * AU;
    config.mu = MU_SUN;
    config.timeStep = DAY / 24.0;

    config.parameters.burnMultiplier = 0.9;
    config.termination.mode = simulation::TerminationMode::ClosestApproach;

    const auto result = analysis::runExperiment(config);

    std::cout << std::setprecision(10)
              << std::scientific;

    std::cout
        << "Integration steps: "
        << result.stepCount << '\n'

        << "Elapsed time (days): "
        << result.metrics.elapsedTime / DAY << '\n'

        << "Final separation (km): "
        << result.metrics.distanceToTarget / KM << '\n'

        << "Minimum separation (km): "
        << result.metrics.minimumDistance / KM << '\n'

        << "Relative velocity (km/s): "
        << result.metrics.relativeVelocity / KM << '\n'

        << "Termination: "
        << simulation::terminationReasonToString(
            result.terminationReason
        ) << '\n';

    return 0;

}
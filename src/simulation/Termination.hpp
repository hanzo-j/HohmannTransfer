#pragma once

#include <cmath>
#include <optional>
#include <stdexcept>

#include "physics/Constants.hpp"
#include "physics/OrbitalState.hpp"

namespace simulation {
    enum class TerminationMode {
        Nominal,
        FixedDuration,
        ClosestApproach,
        FreePropagation
    };

    enum class TerminationReason {
        None,
        NominalTimeReached,
        FixedDurationReached,
        ClosestApproachDetected,
        SearchLimitReached
    };

    struct TerminationConfig {
        TerminationMode mode = TerminationMode::Nominal;

        double fixedDuration = 365.0 * physics::constants::DAY;
        double searchLimit = 730.0 * physics::constants::DAY;
    };

    inline std::optional<double> getTimeLimit(
        const TerminationConfig& config,
        double nominalTime
    ) {
        double limit;

        switch (config.mode) {
            case TerminationMode::Nominal:
                limit = nominalTime;
                break;

            case TerminationMode::FixedDuration:
                limit = config.fixedDuration;
                break;

            case TerminationMode::ClosestApproach:
                limit = config.searchLimit;
                break;

            case TerminationMode::FreePropagation:
                return std::nullopt;

            default:
                throw std::invalid_argument("Invalid termination mode");
        }

        if (!std::isfinite(limit) || limit <= 0.0) {
            throw std::invalid_argument("Invalid simulation duration");
        }

        return limit;
    }

    inline double encounterEventFunction(
        const physics::OrbitalState& spacecraft,
        const physics::OrbitalState& target
    ) {
        const physics::Vector2 relativePosition = spacecraft.position - target.position;
        const physics::Vector2 relativeVelocity = spacecraft.velocity - target.velocity;

        return relativePosition.dot(relativeVelocity);
    }

    inline bool closestApproachDetected(
        double previousEventValue,
        double currentEventValue
    ) {
        return previousEventValue < 0.0 && currentEventValue >= 0.0;
    }

    inline TerminationReason timeLimitReason(
        TerminationMode mode
    ) {
        switch (mode) {
            case TerminationMode::Nominal:
                return TerminationReason::NominalTimeReached;

            case TerminationMode::FixedDuration:
                return TerminationReason::FixedDurationReached;

            case TerminationMode::ClosestApproach:
                return TerminationReason::SearchLimitReached;

            case TerminationMode::FreePropagation:
                return TerminationReason::None;
        }

        throw std::invalid_argument("Invalid termination mode");
    }

    inline const char* terminationReasonToString(
        TerminationReason reason
    ) {
        switch (reason) {

            case TerminationReason::None:
                return "None";

            case TerminationReason::NominalTimeReached:
                return "Nominal time reached";

            case TerminationReason::FixedDurationReached:
                return "Fixed duration reached";

            case TerminationReason::ClosestApproachDetected:
                return "Closest approach detected";

            case TerminationReason::SearchLimitReached:
                return "Search limit reached";

        }

        return "Unknown";
    }
}
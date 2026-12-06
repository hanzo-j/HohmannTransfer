#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "raylib.h"
#include "raymath.h"

namespace visualization {
    struct PlanetVisualProperties {
        double radiusKm;
        double rotationPeriodDays;
        double obliquityDegrees;
    };

    // NASA JPL planetary physical parameters and NASA NSSDC planetary fact sheets

    inline constexpr std::array<PlanetVisualProperties, 8> planetVisuals{{
        {2439.4, 58.6462, 0.034},
        {6051.8, -243.018, 177.4},
        {6371.0, 0.99727, 23.4},
        {3389.5, 1.02596, 25.2},
        {69911, 0.41354, 3.1},
        {58232, 0.44401, 26.7},
        {25362, -0.71833, 97.8},
        {24622, 0.67125, 28.3}
    }};

    inline constexpr double radiusExponent = 0.4;
    inline constexpr double earthRadiusKm = 6371.0;
    inline constexpr double radiansPerDegree = std::numbers::pi_v<double> / 180.0;

    inline float planetRadiusMultiplier(std::size_t planetIndex) {
        return static_cast<float>(std::pow(planetVisuals[planetIndex].radiusKm / earthRadiusKm, radiusExponent));
    }

    struct sceneBodyRadii {
        float sun;
        float departure;
        float destination;
        float spacecraft;
    };

    inline sceneBodyRadii calculateBodyRadii(
        float radius1AU,
        float radius2AU,

        std::size_t departureIndex,
        std::size_t destinationIndex
    ) {
        const float sceneRadius = std::min(radius1AU, radius2AU);
        const float innerRadius = std::min(radius1AU, radius2AU);

        const float multiplier1 = planetRadiusMultiplier(departureIndex);
        const float multiplier2 = planetRadiusMultiplier(destinationIndex);

        const float baseRadius = std::min({
            0.028f * sceneRadius,
            0.12f * radius1AU / multiplier1,
            0.12f * radius2AU / multiplier2
        });

        const float departureRadius = baseRadius * multiplier1;
        const float destinationRadius = baseRadius * multiplier2;

        return {
            std::min(0.055f * sceneRadius, 0.25f * innerRadius),

            departureRadius,
            destinationRadius,

            std::min(
                0.014f * sceneRadius,
                0.5f * std::min(departureRadius, destinationRadius)
            )
        };
    }

    inline double planetTiltRadians(
        std::size_t planetIndex
    ) {
        const auto& properties = planetVisuals[planetIndex];

        const double tilt = properties.rotationPeriodDays < 0.0 ? 180.0 - properties.obliquityDegrees : properties.obliquityDegrees;

        return tilt * radiansPerDegree;
    }

    inline double planetSpinRadians(
        std::size_t planetIndex,
        double elapsedTime
    ) {
        constexpr double tau = 2.0 * std::numbers::pi_v<double>;

        constexpr double secondsPerDay = 86400.0;

        const double periodSeconds = planetVisuals[planetIndex].rotationPeriodDays * secondsPerDay;

        return tau * std::fmod(elapsedTime / periodSeconds, 1.0);
    }

    inline Matrix sphereBaseOrientation() {
        return MatrixRotateX(-std::numbers::pi_v<float> / 2.0f);
    }

    inline Matrix planetOrientation(
        std::size_t planetIndex,
        double elapsedTime
    ) {
        const Matrix spin = MatrixRotateY(
            static_cast<float>(
                planetSpinRadians(
                    planetIndex,
                    elapsedTime
                )
            )
        );

        const Matrix tilt = MatrixRotateZ(
            static_cast<float>(
                planetTiltRadians(planetIndex)
            )
        );

        return MatrixMultiply(spin, tilt);
    }
}
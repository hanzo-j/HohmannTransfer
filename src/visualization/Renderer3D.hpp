#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>
#include <cstddef>

#include "raylib.h"

#include "physics/Constants.hpp"
#include "physics/Vector2.hpp"

#include "CelestialBody.hpp"

#include "ViewOptions.hpp"

namespace visualization {
    inline Vector3 toWorld3D(
        const physics::Vector2& position
    ) {
        using physics::constants::AU;

        return {
            static_cast<float>(position.x / AU),
            0.0f,
            static_cast<float>(position.y / AU)
        };
    };

    inline Camera3D makeDefaultCamera3D(
        float orbitalRadius
    ) {
        Camera3D camera{};

        camera.position = {
            0.0f,
            2.6f * orbitalRadius,
            2.8f * orbitalRadius
        };

        camera.target = {
            0.0f,
            0.0f,
            0.0f
        };

        camera.up = {
            0.0f,
            1.0f,
            0.0f
        };

        camera.fovy = 45.0f;

        camera.projection = CAMERA_PERSPECTIVE;

        return camera;
    }

    inline void drawOrbit3D(
        float radius,
        Color color
    ) {
        constexpr double pi = std::numbers::pi_v<double>;

        constexpr int segments = 360;

        Vector3 previous{
            radius,
            0.0f,
            0.0f
        };

        for (int i = 1; i <= segments; ++i) {
            const double theta = 2.0 * pi * i / segments;

            const Vector3 current{
                static_cast<float>(radius * std::cos(theta)),
                0.0f,
                static_cast<float>(-radius * std::sin(theta))
            };

            DrawLine3D(previous, current, color);

            previous = current;
        }
    }

    inline void drawReferenceTransfer3D(
        double r1,
        double r2,
        Color color 
    ) {
        constexpr double pi = std::numbers::pi_v<double>;

        const double a = (r1 + r2) / 2.0;
        const double b = std::sqrt(r1 * r2);
        const double cx = (r1 - r2) / 2.0;

        constexpr int segments = 120;

        for (int i = 0; i < segments; i += 2) {
            const double t1 = pi * i / segments;
            const double t2 = pi * (i + 1) / segments;

            DrawLine3D(
                toWorld3D({
                    cx + a * std::cos(t1),
                    b * std::sin(t1)
                }),

                toWorld3D({
                    cx + a * std::cos(t2),
                    b * std::sin(t2)
                }),

                color
            );
        }
    }

    inline void drawGrid3D(
        float orbitalRadius
    ) {
        float spacing = 1.0f;

        while (orbitalRadius / spacing > 8.0f) {
            spacing *= 2.0f;
        }

        const int halfLines = static_cast<int>(std::ceil(orbitalRadius * 1.2f / spacing));

        const float extent = halfLines * spacing;

        const Color gridColor(35, 45, 60, 255);
        const Color axisColor(65, 76, 95, 255);

        for (int i = -halfLines; i <= halfLines; ++i) {
            const float p = i * spacing;

            const Color color = i == 0 ? axisColor : gridColor;

            DrawLine3D(
                {p, 0.0f, -extent},
                {p, 0.0f, extent},
                color
            );

            DrawLine3D(
                {-extent, 0.0f, p},
                {extent, 0.0f, p},
                color
            );
        }
    }

    inline void drawTrail3D(
        const std::vector<physics::Vector2>& trail,
        Color color
    ) {
        if (trail.size() < 2) {
            return;
        }

        constexpr std::size_t maxSegments = 12000;

        const std::size_t last = trail.size() - 1;
        const std::size_t stride = std::max<std::size_t>(1, (last + maxSegments - 1) / maxSegments);

        for (std::size_t i = 0; i < last; i += stride) {
            const std::size_t next = std::min(i + stride, last);

            DrawLine3D(
                toWorld3D(trail[i]),
                toWorld3D(trail[next]),

                color
            );
        }
    }

    inline void drawScene3D(
        const Camera3D& camera,

        double r1,
        double r2,

        const physics::Vector2& departure,
        const physics::Vector2& destination,
        const physics::Vector2& spacecraft,

        const std::vector<physics::Vector2>& trail,

        Color departureColor,
        Color destinationColor,
        Color trajectoryColor,

        CelestialAssets& celestial,

        std::size_t departureIndex,
        std::size_t destinationIndex,

        double elapsedTime,

        const ViewOptions& options
    ) {
        using physics::constants::AU;

        const float radius1 = static_cast<float>(r1 / AU);
        const float radius2 = static_cast<float>(r2 / AU);

        const float sceneRadius = std::max(radius1, radius2);

        const auto bodyRadii = calculateBodyRadii(
            radius1,
            radius2,

            departureIndex,
            destinationIndex
        );

        BeginMode3D(camera);

        if (options.grid) drawGrid3D(sceneRadius);

        if (options.orbits) {
            drawOrbit3D(radius1, departureColor);
            drawOrbit3D(radius2, destinationColor);
        }

        if (options.reference) {
            drawReferenceTransfer3D(
                r1,
                r2,
                Color{133, 137, 152, 255}
            );
        }

        if (options.trail) {
            drawTrail3D(
                trail,
                trajectoryColor
            );
        }

        celestial.drawSun(
            bodyRadii.sun
        );

        celestial.drawPlanet(
            departureIndex,

            toWorld3D(departure),

            bodyRadii.departure,

            departureColor,

            elapsedTime
        );

        celestial.drawPlanet(
            destinationIndex,

            toWorld3D(destination),

            bodyRadii.destination,

            destinationColor,

            elapsedTime
        );

        DrawSphereEx(
            toWorld3D(spacecraft),
            bodyRadii.spacecraft,
            16,
            16,
            WHITE
        );

        constexpr std::size_t earthIndex = 2;

        if (departureIndex == earthIndex) {
            celestial.drawEarthEffects(
                toWorld3D(departure),

                bodyRadii.departure,

                elapsedTime,

                camera.position
            );
        }

        if (destinationIndex == earthIndex) {
            celestial.drawEarthEffects(
                toWorld3D(destination),

                bodyRadii.destination,

                elapsedTime,

                camera.position
            );
        }

        constexpr std::size_t saturnIndex = 5;

        if (departureIndex == saturnIndex) {
            celestial.drawSaturnRings(
                toWorld3D(departure),

                bodyRadii.departure
            );
        }

        if (destinationIndex == saturnIndex) {
            celestial.drawSaturnRings(
                toWorld3D(destination),

                bodyRadii.destination
            );
        }

        EndMode3D();
    }
}
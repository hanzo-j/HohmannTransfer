#pragma once

#include <iomanip>
#include <sstream>
#include <string>
#include <optional>

#include "raylib.h"

#include "physics/Constants.hpp"
#include "simulation/Simulation.hpp"

#include "Theme.hpp"

namespace ui {
    inline std::string diagnosticNumber(
        double value,
        int precision = 4,
        bool scientific = false
    ) {
        std::ostringstream stream;

        if (scientific) {
            stream << std::scientific;
        } else {
            stream << std::fixed;
        }

        stream << std::setprecision(precision) << value;

        return stream.str();
    }

    inline std::string diagnosticOptional(
        const std::optional<double>& value,
        double unitScale = 1.0,
        int precision = 4,
        bool scientific = false
    ) {
        if (!value.has_value()) {
            return "N/A";
        }

        return diagnosticNumber(
            value.value() / unitScale,
            precision,
            scientific
        );
    }

    inline void diagnosticRow(
        Font font,
        float x,
        float y,
        float width,
        const std::string& label,
        const std::string& value
    ) {
        constexpr float fontSize = 15.0f;
        constexpr float spacing = 1.0f;

        DrawTextEx(
            font,
            label.c_str(),
            {x, y},
            fontSize,
            spacing,
            muted
        );

        const float valueWidth = MeasureTextEx(
            font,
            value.c_str(),
            fontSize,
            spacing
        ).x;

        DrawTextEx(
            font,
            value.c_str(),
            {x + width - valueWidth, y},
            fontSize,
            spacing,
            text
        );
    }

    inline void drawDiagnostics(
        Font font,
        Rectangle bounds,
        const simulation::Simulation& sim
    ) {
        using namespace physics::constants;

        const auto elements = sim.getOrbitalElements();
        const auto& metrics = sim.getMetrics();

        constexpr float padding = 14.0f;
        constexpr float rowHeight = 22.0f;

        DrawRectangleRounded(
            bounds,
            0.04f,
            8,
            Color{16, 18, 27, 245}
        );

        const float x = bounds.x + padding;
        const float width = bounds.width - 2.0f * padding;

        float y = bounds.y + padding;

        auto heading = [&](const char* title) {
            DrawTextEx(
                font,
                title,
                {x, y},
                17.0f,
                1.0f,
                purple
            );

            y += 25.0f;

            DrawLineEx(
                {x, y},
                {x + width, y},
                1.0f,
                border
            );

            y += 10.0f;
        };

        auto row = [&](const std::string& label, const std::string& value) {
            diagnosticRow(
                font,
                x,
                y,
                width, 
                label,
                value
            );

            y += rowHeight;
        };

        heading("ORBITAL DIAGNOSTICS");

        row(
            "Semi-major axis (AU)",
            diagnosticOptional(
                elements.semiMajorAxis, AU
            )
        );

        row(
            "Eccentricity",
            diagnosticNumber(elements.eccentricity, 6)
        );

        row(
            "Periapsis (AU)",
            diagnosticNumber(elements.periapsis / AU)
        );
        
        row(
            "Apoapsis (AU)",
            diagnosticOptional(elements.apoapsis, AU)
        );

        row(
            "Orbital period (d)",
            diagnosticOptional(elements.period, DAY, 2)
        );

        row(
            "Energy (MJ/kg)",
            diagnosticNumber(elements.specificEnergy / 1e6, 3)
        );

        y += 12.0f;

        heading("ENCOUNTER METRICS");

        row(
            "Min. separation (km)",
            diagnosticNumber(
                metrics.minimumDistance / KM,
                4,
                true
            )
        );

        row(
            "Closest recorded time (d)",
            diagnosticNumber(
                metrics.closestApproachTime / DAY
            )
        );

        row(
            "Relative speed (km/s)",
            diagnosticNumber(
                metrics.relativeVelocity / KM
            )
        );

        row(
            "Max. energy error",
            diagnosticOptional(
                metrics.maxRelativeEnergyError,
                1.0,
                3,
                true
            )
        );

        row(
            "Max. momentum error",
            diagnosticOptional(
                metrics.maxRelativeMomentumError,
                1.0,
                3,
                true
            )
        );
    }
}
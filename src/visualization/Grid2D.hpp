#pragma once

#include <cmath>

#include "raylib.h"
#include "physics/Constants.hpp"

namespace visualization {
    inline double gridStart(
        double origin,
        double spacing
    ) {
        double start = std::fmod(origin, spacing);

        if (start < 0.0) {
            start += spacing;
        }

        return start;
    }

    inline void drawGridLayer(
        ::Vector2 origin,
        double spacing,
        int width,
        int height,
        Color color
    ) {
        for (double x = gridStart(origin.x, spacing); x < width; x += spacing) {
            const int px = static_cast<int>(std::lround(x));

            DrawLine(px, 0, px, height, color);
        }

        for (double y = gridStart(origin.y, spacing); y < height; y += spacing) {
            const int py = static_cast<int>(std::lround(y));

            DrawLine(0, py, width, py, color);
        }
    }

    inline double drawWorldGrid(
        ::Vector2 origin,
        double scale,
        int width,
        int height
    ) {
        using physics::constants::AU;

        const double pixelsPerAU = scale * AU;

        double majorAU = 1.0;

        while (majorAU * pixelsPerAU < 30.0) {
            majorAU *= 2.0;
        }

        const double majorSpacing = majorAU * pixelsPerAU;
        const double minorSpacing = pixelsPerAU / 4.0;

        if (majorAU == 1.0 && minorSpacing >= 20.0) {
            drawGridLayer(
                origin,
                minorSpacing,
                width,
                height,
                Color{20, 28, 40, 255}
            );
        }

        drawGridLayer(
            origin,
            majorSpacing,
            width,
            height,
            Color{44, 55, 72, 255}
        );

        const Color axisColor{65, 76, 95, 255};

        if (origin.x >= 0 && origin.x < width) {
            const int x = static_cast<int>(std::lround(origin.x));

            DrawLine(x, 0, x, height, axisColor);
        }

        if (origin.y >= 0 && origin.y < height) {
            const int y = static_cast<int>(std::lround(origin.y));

            DrawLine(0, y, width, y, axisColor);
        }

        return majorAU;
    }
}
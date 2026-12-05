#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "physics/PlanetPresets.hpp"
#include "Controls.hpp"
#include "Theme.hpp"

namespace ui {
    inline constexpr float dropdownRowHeight = 30.0f;
    inline constexpr float dropdownSpacing = 2.0f;

    inline Rectangle planetOptionBounds(
        Rectangle anchor,
        std::size_t index
    ) {
        return {
            anchor.x,
            anchor.y + anchor.height + 4.0f + index * (dropdownRowHeight + dropdownSpacing),
            anchor.width,
            dropdownRowHeight
        };
    }

    inline std::optional<std::size_t> planetOptionAtMouse(
        Rectangle anchor
    ) {
        for (std::size_t i = 0; i < physics::planets.size(); ++i) {
            if (hit(planetOptionBounds(anchor, i))) {
                return i;
            }
        }

        return std::nullopt;
    }

    inline void drawPlanetDropdown(
        Font font,
        Rectangle anchor,
        std::size_t selected,
        std::size_t excluded,
        const std::array<Color, physics::planets.size()>& colors
    ) {
        for (std::size_t i = 0; i < physics::planets.size(); ++i) {
            const Rectangle bounds = planetOptionBounds(anchor, i);

            const bool enabled = i != excluded;

            textButton(
                bounds,
                font,
                physics::planets[i].name,
                enabled
            );

            DrawCircleV(
                {
                    bounds.x + 12.0f,
                    bounds.y + bounds.height / 2.0f
                },
                4.5f,
                enabled ? colors[i] : muted
            );

            if (i == selected) {
                DrawCircleV(
                    {
                        bounds.x + bounds.width - 12.0f,
                        bounds.y + bounds.height / 2.0f
                    },
                    3.0f,
                    purple
                );
            }
        }
    }
}
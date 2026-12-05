#pragma once

#include <algorithm>
#include <cmath>

#include "raylib.h"

namespace visualization {
    struct OrbitCamera2D {
        double zoom = 1.0;

        ::Vector2 offset{0.0f, 0.0f};
        
        bool dragging = false;

        void reset() {
            zoom = 1.0;

            offset = {0.0f, 0.0f};

            dragging = false;
        }

        void update(Rectangle viewport, bool keyboardBlocked) {
            const ::Vector2 mouse = GetMousePosition();

            const bool hovered = CheckCollisionPointRec(mouse, viewport);

            if (!keyboardBlocked && IsKeyPressed(KEY_C)) {
                reset();
            }

            if (hovered) {
                const float wheel = GetMouseWheelMove();

                if (wheel != 0.0f) {
                    const double previousZoom = zoom;

                    zoom = std::clamp(
                        zoom * std::pow(1.15, wheel),
                        0.25,
                        20.0
                    );

                    const double ratio = zoom / previousZoom;

                    const float mouseX = mouse.x - viewport.x - viewport.width / 2.0f;
                    const float mouseY = mouse.y - viewport.y - viewport.height / 2.0f - 8.0f;

                    offset.x = static_cast<float>(
                        mouseX - (mouseX - offset.x) * ratio
                    );

                    offset.y = static_cast<float>(
                        mouseY - (mouseY - offset.y) * ratio
                    );
                }
            }

            if (hovered && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
                dragging = true;
            }

            if (!IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
                dragging = false;
            }

            if (dragging) {
                const ::Vector2 delta = GetMouseDelta();

                offset.x += delta.x;
                offset.y += delta.y;
            }
        }
    };
}
#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

#include "raylib.h"

namespace visualization {
    struct OrbitCamera3D {
        static constexpr double pi = std::numbers::pi_v<double>;

        static constexpr double radians = pi / 180.0;

        double azimuth = 0.0;
        double elevation = 43.0 * radians;
        double distance = 3.82;

        float referenceRadius = 0.0f;

        ::Vector3 target{0.0f, 0.0f, 0.0f};

        enum class DragMode {
            None,
            Rotate,
            Pan
        };

        DragMode dragMode = DragMode::None;

        void cancelDrag() {
            dragMode = DragMode::None;
        }

        void reset(float sceneRadius) {
            referenceRadius = sceneRadius;

            azimuth = 0.0;
            elevation = 43.0 * radians;
            distance = 3.82 * sceneRadius;

            target = {0.0f, 0.0f, 0.0f};

            cancelDrag();
        }

        ::Camera3D GetCamera() const {
            ::Camera3D camera{};

            camera.position = {
                target.x + static_cast<float>(distance * std::cos(elevation) * std::sin(azimuth)),
                target.y + static_cast<float>(distance * std::sin(elevation)),
                target.z + static_cast<float>(distance * std::cos(elevation) * std::cos(azimuth)) 
            };

            camera.target = target;
            camera.up = {0.0f, 1.0f, 0.0f};

            camera.fovy = 45.0f;
            camera.projection = CAMERA_PERSPECTIVE;

            return camera;
        }

        void rotate(::Vector2 delta) {
            constexpr double sensitivity = 0.005;

            azimuth -= delta.x * sensitivity;
            elevation += delta.y * sensitivity;

            azimuth = std::remainder(azimuth, 2.0 * pi);

            elevation = std::clamp(elevation, -85.0 * radians, 85.0 * radians);
        }

        void pan(
            ::Vector2 delta,
            float viewportHeight
        ) {
            const double unitsPerPixel = 2.0 * distance * std::tan(22.5 * radians) / viewportHeight;

            const ::Vector3 right{
                static_cast<float>(std::cos(azimuth)),
                0.0f,
                static_cast<float>(-std::sin(azimuth))
            };

            const ::Vector3 up{
                static_cast<float>(-std::sin(elevation) * std::sin(azimuth)),
                static_cast<float>(std::cos(elevation)),
                static_cast<float>(-std::sin(elevation) * std::cos(azimuth))
            };

            const float dx = static_cast<float>(
                -delta.x * unitsPerPixel
            );

            const float dy = static_cast<float>(
                delta.y * unitsPerPixel
            );

            target.x += right.x * dx + up.x * dy;
            target.y += right.y * dx + up.y * dy;
            target.z += right.z * dx + up.z * dy;
        }

        void zoom(float wheel) {
            distance *= std::pow(0.85, wheel);

            distance = std::clamp(
                distance,
                0.12 * referenceRadius,
                12.0 * referenceRadius
            );
        }

        void update(
            Rectangle viewport,
            bool keyboardBlocked,
            float sceneRadius
        ) {
            if (referenceRadius != sceneRadius) {
                reset(sceneRadius);
            }

            if (keyboardBlocked) {
                cancelDrag();
                
                return;
            }

            if (IsKeyPressed(KEY_C)) {
                reset(sceneRadius);

                return;
            }

            const bool inside = CheckCollisionPointRec(
                GetMousePosition(),
                viewport
            );

            if (inside) {
                const float wheel = GetMouseWheelMove();

                if (wheel != 0.0f) {
                    zoom(wheel);
                }

                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    dragMode = DragMode::Rotate;
                }

                else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
                    dragMode = DragMode::Pan;
                }
            }

            const ::Vector2 delta = GetMouseDelta();

            if (dragMode == DragMode::Rotate) {
                if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                    rotate(delta);
                } else {
                    cancelDrag();
                }

            } else if (dragMode == DragMode::Pan) {
                if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
                    pan(delta, viewport.height);
                } else {
                    cancelDrag();
                }
            }
        }
    };
}
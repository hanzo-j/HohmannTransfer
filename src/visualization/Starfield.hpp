#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <random>

#include "raylib.h"
#include "raymath.h"

namespace visualization {
    struct Star {
        ::Vector3 direction;
        Color color;
        float radius;
    };

    inline constexpr std::size_t starCount = 3200;

    inline std::array<Star, starCount> generateStars() {
        std::array<Star, starCount> stars{};

        std::mt19937 generator(42);

        std::uniform_real_distribution<float> uniform(0.0f, 1.0f);

        constexpr float tau = 2.0f * std::numbers::pi_v<float>;

        for (auto& star : stars) {
            const float y = 2.0f * uniform(generator) - 1.0f;
            const float theta = tau * uniform(generator);

            const float r = std::sqrt(std::max(0.0f, 1.0f - y * y));

            star.direction = {
                r * std::cos(theta),
                y,
                r * std::sin(theta)
            };

            const float brightness = std::pow(uniform(generator), 4.0f);

            const auto intensity = static_cast<unsigned char>(45.0f + 185.0f * brightness);
            
            star.color = {
                intensity,
                intensity,
                intensity,
                255
            };

            star.radius = brightness > 0.85f ? 1.2f : 0.5f;
        }

        return stars;
    }

    inline void drawStarfield(
        const ::Camera3D& camera,

        int width,
        int height
    ) {
        static const auto stars = generateStars();

        const ::Vector3 forward = Vector3Normalize(
            Vector3Subtract(
                camera.target,
                camera.position
            )
        );

        const ::Vector3 right = Vector3Normalize(
            Vector3CrossProduct(
                forward,
                camera.up
            )
        );

        const ::Vector3 up = Vector3CrossProduct(
            right,
            forward
        );

        constexpr float radians = std::numbers::pi_v<float> / 180.0f;

        const float focalLength = height / (2.0f * std::tan(camera.fovy * radians / 2.0f));

        for (const auto& star : stars) {
            const float depth = Vector3DotProduct(
                star.direction,
                forward
            );

            if (depth <= 0.0f) {
                continue;
            }

            const float x = width / 2.0f + focalLength * Vector3DotProduct(star.direction, right) / depth;
            const float y = height / 2.0f - focalLength * Vector3DotProduct(star.direction, up) / depth;

            if (x < 0.0f || x >= width || y < 0.0f || y >= height) {
                continue;
            }

            if (star.radius <= 0.5f) {
                DrawPixel(
                    static_cast<int>(x),
                    static_cast<int>(y),
                    star.color
                );
            } else {
                DrawCircleV(
                    {x, y},
                    star.radius,
                    star.color
                );
            }
        }
    }
}
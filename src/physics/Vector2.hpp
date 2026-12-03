#pragma once

#include <cmath>

namespace physics {
    struct Vector2 {
        double x = 0.0;
        double y = 0.0;

        constexpr Vector2 operator+(const Vector2& v) const {
            return {x + v.x, y + v.y};
        }

        constexpr Vector2 operator-(const Vector2& v) const {
            return {x - v.x, y - v.y};
        }

        constexpr Vector2 operator*(double s) const {
            return {x * s, y * s};
        }

        constexpr Vector2 operator/(double s) const {
            return {x / s, y / s};
        }

        constexpr double dot(const Vector2& v) const {
            return x * v.x + y * v.y;
        }

        constexpr double cross(const Vector2& v) const {
            return x * v.y - y * v.x;
        }

        constexpr double normSquared() const {
            return x * x + y * y;
        }

        double norm() const {
            return std::hypot(x, y);
        }
    };
}
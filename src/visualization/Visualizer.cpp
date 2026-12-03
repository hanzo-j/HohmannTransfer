#include <algorithm>
#include <vector>

#include "physics/Constants.hpp"
#include "physics/Hohmann.hpp"
#include "physics/Integrator.hpp"

#include "raylib.h"

int main() {
    using namespace physics::constants;

    constexpr int WIDTH = 1100;
    constexpr int HEIGHT = 800;

    const double r1 = AU;
    const double r2 = 1.524 * AU;

    const auto solution = physics::calculateHohmann(r1, r2, MU_SUN);

    physics::OrbitalState state{
        {r1, 0.0},
        {0.0, solution.transferVelocity1}
    };

    double elapsedTime = 0.0;
    const double timeStep = DAY / 24.0;

    const double scale = 300.0 / r2;

    const ::Vector2 centre{
        WIDTH / 2.0f,
        HEIGHT / 2.0f
    };

    auto toScreen = [&](const physics::Vector2& p) {
        return ::Vector2{
            centre.x + static_cast<float>(p.x * scale),
            centre.y - static_cast<float>(p.y * scale)
        };
    };

    std::vector<::Vector2> trail;
    trail.push_back(toScreen(state.position));

    InitWindow(WIDTH, HEIGHT, "Hohmann Transfer Simulator");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        for (int i=0; i < 12; ++i) {
            if (elapsedTime >= solution.transferTime) break;

            const double dt = std::min(
                timeStep,
                solution.transferTime - elapsedTime
            );

            state = physics::rk4Step(state, dt, MU_SUN);
            elapsedTime += dt;

            trail.push_back(toScreen(state.position));
        }

        BeginDrawing();

        ClearBackground(Color{10, 15, 26, 255});

        DrawCircleLines(
            WIDTH / 2, HEIGHT / 2,
            static_cast<float>(r1 * scale),
            BLUE
        );

        DrawCircleLines(
            WIDTH / 2, HEIGHT / 2,
            static_cast<float>(r2 * scale),
            RED
        );

        DrawCircleV(centre, 12.0f, GOLD);

        for (std::size_t i=1; i < trail.size(); ++i) {
            DrawLineV(trail[i - 1], trail[i], GREEN);
        }

        DrawCircleV(toScreen(state.position), 5.0f, WHITE);

        DrawText("HOHMANN TRANSFER SIMULATOR",
                 25, 25, 24, RAYWHITE);

        DrawText(
            TextFormat("Elapsed time: %.2f days",
                       elapsedTime / DAY),
            25, 65, 18, LIGHTGRAY
        );

        DrawText(
            TextFormat("Velocity: %.4f km/s",
                       state.velocity.norm() / KM),
            25, 90, 18, LIGHTGRAY
        );

        if (elapsedTime >= solution.transferTime) {
            DrawText("TRANSFER COMPLETE",
                     25, 125, 18, GREEN);
        }

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
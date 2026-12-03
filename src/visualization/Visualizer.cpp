#include <algorithm>
#include <vector>

#include "physics/Constants.hpp"
#include "physics/Hohmann.hpp"
#include "physics/Integrator.hpp"

#include "physics/CircularOrbit.hpp"

#include "simulation/Mission.hpp"

#include "raylib.h"

bool keyRepeated(int key) {
    return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

int main() {
    using namespace physics::constants;

    constexpr int WIDTH = 1100;
    constexpr int HEIGHT = 800;

    const double r1 = AU;
    const double r2 = 1.524 * AU;

    const auto solution = physics::calculateHohmann(r1, r2, MU_SUN);

    simulation::MissionParameters parameters{};

    physics::OrbitalState state = simulation::initialState(solution, parameters);

    double elapsedTime = 0.0;
    const double timeStep = DAY / 24.0;

    bool running = false;

    double simulationSpeed = 30.0;
    double accumulator = 0.0;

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
        if (!running && elapsedTime == 0.0) {

            if (keyRepeated(KEY_A)) parameters.burnMultiplier -= 0.01;

            if (keyRepeated(KEY_D)) parameters.burnMultiplier += 0.01;

            if (keyRepeated(KEY_Q)) parameters.burnAngle -= DEG_TO_RAD;

            if (keyRepeated(KEY_E)) parameters.burnAngle += DEG_TO_RAD;

            if (keyRepeated(KEY_Z)) parameters.phaseOffset -= DEG_TO_RAD;

            if (keyRepeated(KEY_X)) parameters.phaseOffset += DEG_TO_RAD;

            if (IsKeyPressed(KEY_I)) parameters = {};

            parameters.burnMultiplier = std::clamp(
                parameters.burnMultiplier, 0.0, 2.0
            );

            parameters.burnAngle = std::clamp(
                parameters.burnAngle,
                -30.0 * DEG_TO_RAD,
                 30.0 * DEG_TO_RAD
            );

            state = simulation::initialState(
                solution, parameters
            );

            trail.clear();
            trail.push_back(toScreen(state.position));
        }

        if (IsKeyPressed(KEY_SPACE)) {
            if (elapsedTime < solution.transferTime) {
                running = !running;
            }
        }

        if (IsKeyPressed(KEY_UP)) {
            simulationSpeed = std::min(
                simulationSpeed * 2.0, 240.0
            );
        }

        if (IsKeyPressed(KEY_DOWN)) {
            simulationSpeed = std::max(
                simulationSpeed / 2.0, 1.0
            );
        }

        if (IsKeyPressed(KEY_R)) {

            state = simulation::initialState(solution, parameters);

            elapsedTime = 0.0;
            accumulator = 0.0;
            running = false;

            trail.clear();
            trail.push_back(toScreen(state.position));
        }

        if (running) {

            accumulator += static_cast<double>(
                GetFrameTime()
            ) * simulationSpeed * DAY;

            while (elapsedTime < solution.transferTime) {

                const double dt = std::min(
                    timeStep,
                    solution.transferTime - elapsedTime
                );

                if (accumulator < dt)
                    break;

                state = physics::rk4Step(
                    state, dt, MU_SUN
                );

                elapsedTime += dt;
                accumulator -= dt;

                trail.push_back(
                    toScreen(state.position)
                );
            }

            if (elapsedTime >= solution.transferTime) {
                running = false;
                accumulator = 0.0;
            }
        }

        const physics::Vector2 earthPosition = physics::circularOrbitPosition(
            r1,
            MU_SUN,
            0.0,
            elapsedTime
        );

        const physics::Vector2 marsPosition = physics::circularOrbitPosition(
            r2,
            MU_SUN,
            simulation::targetPhaseAngle(solution, parameters),
            elapsedTime
        );

        const double distanceToMars = (state.position - marsPosition).norm();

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

        const ::Vector2 earthScreen = toScreen(earthPosition);
        const ::Vector2 marsScreen = toScreen(marsPosition);

        DrawCircleV(earthScreen, 7.0f, BLUE);
        DrawCircleV(marsScreen, 6.0f, RED);

        DrawText(
            "Earth",
            static_cast<int>(earthScreen.x) + 12,
            static_cast<int>(earthScreen.y) - 8,
            16,
            BLUE
        );

        DrawText(
            "Mars",
            static_cast<int>(marsScreen.x) + 12,
            static_cast<int>(marsScreen.y) - 8,
            16, 
            RED
        );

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

                DrawText(
            TextFormat("Distance to Mars: %.3e km",
                       distanceToMars / KM),
            25, 115, 18, LIGHTGRAY
        );

        DrawText(
            TextFormat("Playback: %.2f days/sec",
                       simulationSpeed),
            25, 140, 18, LIGHTGRAY
        );

        if (elapsedTime >= solution.transferTime) {

            DrawText("SIMULATION COMPLETE",
                     25, 170, 18, GREEN);

        } else if (running) {

            DrawText("SIMULATION RUNNING",
                     25, 170, 18, GREEN);

        } else {

            DrawText("SIMULATION PAUSED",
                     25, 170, 18, GOLD);
        }

        DrawText(
            "SPACE: Play/Pause   R: Reset   UP/DOWN: Speed",
            25, HEIGHT - 35, 16, GRAY
        );

                DrawText(
            TextFormat("Burn magnitude: %.0f%%",
                parameters.burnMultiplier * 100.0),
            25, 205, 18, LIGHTGRAY
        );

        DrawText(
            TextFormat("Burn angle: %+.1f deg",
                parameters.burnAngle * RAD_TO_DEG),
            25, 230, 18, LIGHTGRAY
        );

        DrawText(
            TextFormat("Phase offset: %+.1f deg",
                parameters.phaseOffset * RAD_TO_DEG),
            25, 255, 18, LIGHTGRAY
        );

        DrawText(
            "A/D: Burn   Q/E: Angle   Z/X: Phase   I: Ideal",
            25, HEIGHT - 60, 16, GRAY
        );

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
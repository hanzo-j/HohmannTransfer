#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include <array>

#include "physics/Constants.hpp"
#include "physics/Hohmann.hpp"
#include "physics/Integrator.hpp"
#include "physics/CircularOrbit.hpp"
#include "physics/PlanetPresets.hpp"

#include "simulation/Mission.hpp"
#include "simulation/Simulation.hpp"

#include "raylib.h"
#include "ui/Controls.hpp"
#include "ui/Diagnostics.hpp"
#include "ui/PlanetDropdown.hpp"

#include "Camera2D.hpp"
#include "Camera3D.hpp"
#include "Grid2D.hpp"
#include "Renderer3D.hpp"

#include "Starfield.hpp"
#include "ViewOptions.hpp"

namespace {
    using namespace physics::constants;

    constexpr int WIDTH = 1200, HEIGHT = 850;
    constexpr int VIEW_W = 826, VIEW_H = 570;

    constexpr Rectangle VIEW_FRAME{320, 112, 842, 586};
    constexpr Rectangle VIEW_RECT{328, 120, 826, 570};
    constexpr Rectangle RESET{650, 723, 46, 46};
    constexpr Rectangle PLAY{708, 712, 68, 68};
    constexpr Rectangle STOP{788, 723, 46, 46};
    constexpr Rectangle MODE_BUTTON{870, 40, 280, 32};
    constexpr Rectangle DURATION_MINUS{870, 78, 30, 26};
    constexpr Rectangle DURATION_PLUS{1120, 78, 30, 26};
    constexpr Rectangle DEPARTURE_BUTTON{570, 40, 140, 32};
    constexpr Rectangle DESTINATION_BUTTON{720, 40, 140, 32};

    constexpr std::array<Color, 8> planetColors{
        ui::mercury,
        ui::venus,
        ui::earth,
        ui::mars,
        ui::jupiter,
        ui::saturn,
        ui::uranus,
        ui::neptune
    };

    static_assert(
        planetColors.size() == physics::planets.size(),
        "Planet and color catalogues must have equal sizes"
    );

    enum class Playback { 
        Ready, 
        Running, 
        Paused, 
        Complete, 
        Stopped 
    };

    enum class PlanetMenu {
        None,
        Departure,
        Destination
    };

    enum class CameraFocus {
        Free,
        Sun,
        Departure,
        Destination,
        Spacecraft
    };

    void drawOrbit(::Vector2 center,float radius,Color color) {
        for(int i = 0; i < 256; ++i) {
            const double a = 2 * PI * i / 256, b = 2 * PI * (i+1) / 256;

            DrawLineEx(
                {
                    center.x + radius * static_cast<float>(std::cos(a)), 
                    center.y - radius * static_cast<float>(std::sin(a))
                }, {
                    center.x + radius * static_cast<float>(std::cos(b)),
                    center.y - radius * static_cast<float>(std::sin(b))
                },
                1.0f,
                color
            );
        }
    }

    const char* terminationModeLabel(
        simulation::TerminationMode mode
    ) {
        using simulation::TerminationMode;

        switch (mode) {
            case TerminationMode::Nominal:
                return "Nominal transfer";
            case TerminationMode::FixedDuration:
                return "Fixed duration";
            case TerminationMode::ClosestApproach:
                return "Closest approach";
            case TerminationMode::FreePropagation:
                return "Free propagation";
        }

        return "Unknown";
    }

    simulation::TerminationMode nextTerminationMode(
        simulation::TerminationMode mode
    ) {
        using simulation::TerminationMode;

        switch (mode) {
            case TerminationMode::Nominal:
                return TerminationMode::FixedDuration;
            case TerminationMode::FixedDuration:
                return TerminationMode::ClosestApproach;
            case TerminationMode::ClosestApproach:
                return TerminationMode::FreePropagation;
            case TerminationMode::FreePropagation:
                return TerminationMode::Nominal;
        }

        return TerminationMode::Nominal;
    }
}

int main() {
    std::size_t departureIndex = 2;
    std::size_t destinationIndex = 3;

    PlanetMenu planetMenu = PlanetMenu::None;

    simulation::MissionParameters parameters{};

    double timeStep = DAY / 24.0;
    double simulationSpeed = 30.0;
    double accumulator = 0.0;

    simulation::SimulationConfig config{};

    config.r1 = physics::planets[departureIndex].orbitalRadius;
    config.r2 = physics::planets[destinationIndex].orbitalRadius;
    config.mu = MU_SUN;
    config.timeStep = timeStep;
    config.parameters = parameters;

    simulation::Simulation sim(config);

    Playback playback = Playback::Ready;

    bool showDiagnostics = false;

    visualization::OrbitCamera2D camera{};
    visualization::OrbitCamera3D orbitCamera3D{};

    bool view3D = false;

    CameraFocus cameraFocus = CameraFocus::Free;

    visualization::ViewOptions viewOptions{};

    std::vector<physics::Vector2> trail{
        sim.getSpacecraft().position
    };

    ui::ParameterControl burn{{64,300,42,335},{48,665,74,31},0,200,100,true};
    ui::ParameterControl angle{{171,365,4,235},{138,665,70,31},-30,30,0};
    ui::ParameterControl phase{{260,365,4,235},{227,665,70,31},-180,180,0};

    SetConfigFlags(FLAG_MSAA_4X_HINT);

    InitWindow(WIDTH, HEIGHT, "Hohmann Transfer Simulator");
    SetExitKey(KEY_NULL); // Escape cancels field edits rather than closing the program.

    SetTargetFPS(60);

    RenderTexture2D target = LoadRenderTexture(VIEW_W, VIEW_H);

    if (!IsRenderTextureValid(target)) { 
        CloseWindow(); 
        return 1; 
    }

    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);

    visualization::CelestialAssets celestial{};

    celestial.load();

    Font titleFont = GetFontDefault();
    Font font = GetFontDefault();

    bool ownsFont = false;

    const char* fontPath = "assets/fonts/Interface.ttf";

    if (!FileExists(fontPath)) fontPath = "C:/Windows/Fonts/seguisb.ttf";

    if(FileExists(fontPath)) {
        Font candidate = LoadFontEx(fontPath, 20, nullptr, 0);

        if(candidate.texture.id != 0 && candidate.texture.id != titleFont.texture.id) {
            font = candidate; 
            ownsFont = true;

            SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
        }
    }

    auto syncParameters = [&] {
        parameters.burnMultiplier = burn.value / 100.0;
        parameters.burnAngle = angle.value * DEG_TO_RAD;
        parameters.phaseOffset = phase.value * DEG_TO_RAD;
    };

    auto rebuildSimulation = [&] {
        syncParameters();

        config.parameters = parameters;
        config.timeStep = timeStep;

        sim = simulation::Simulation(config);

        trail.assign(
            1,
            sim.getSpacecraft().position
        );
    };

    auto reset = [&] {
        rebuildSimulation();

        accumulator = 0.0;

        playback = Playback::Ready;
    };

    auto togglePlayback = [&] {
        if (playback == Playback::Running) playback = Playback::Paused;
        else if(playback == Playback::Ready || playback == Playback::Paused) playback = Playback::Running;
    };

    auto stop = [&] {
        if (playback == Playback::Running || playback == Playback::Paused) {
            playback = Playback::Stopped; 
            accumulator = 0.0;
        }
    };

    while (!WindowShouldClose()) {
        const bool ready = playback == Playback::Ready;
        const bool wasEditing = burn.editing || angle.editing || phase.editing;

        burn.update(ready); 
        angle.update(ready); 
        phase.update(ready);

        const bool keyboardBlocked = wasEditing || burn.editing || angle.editing || phase.editing;

        viewOptions.update(
            keyboardBlocked || planetMenu != PlanetMenu::None
        );

        if (!keyboardBlocked && IsKeyPressed(KEY_F3)) {
            view3D = !view3D;
        }

        if (view3D && !keyboardBlocked && planetMenu == PlanetMenu::None && IsKeyPressed(KEY_F4)) {
            switch (cameraFocus) {
                case CameraFocus::Free:
                    cameraFocus = CameraFocus::Sun;
                    break;
                case CameraFocus::Sun:
                    cameraFocus = CameraFocus::Departure;
                    break;
                case CameraFocus::Departure:
                    cameraFocus = CameraFocus::Destination;
                    break;
                case CameraFocus::Destination:
                    cameraFocus = CameraFocus::Spacecraft;
                    break;
                case CameraFocus::Spacecraft:
                    cameraFocus = CameraFocus::Free;
                    break;
            }

            orbitCamera3D.cancelDrag();
        }

        if (!view3D) {
            camera.update(VIEW_RECT, keyboardBlocked);
        }

        if (!keyboardBlocked) {
            if (IsKeyPressed(KEY_F2)) {
                showDiagnostics = !showDiagnostics;
            }

            if (ui::repeated(KEY_UP)) simulationSpeed = std::min(480.0, simulationSpeed * 2.0);
            if (ui::repeated(KEY_DOWN)) simulationSpeed = std::max(1.0, simulationSpeed / 2.0);

            if(ready) {
                if (ui::repeated(KEY_LEFT_BRACKET)) timeStep = std::max(450.0, timeStep / 2.0);
                if (ui::repeated(KEY_RIGHT_BRACKET)) timeStep = std::min(48.0 * 3600, timeStep * 2.0);
                if (ui::repeated(KEY_A)) burn.set(burn.value - 1);
                if (ui::repeated(KEY_D)) burn.set(burn.value + 1);
                if (ui::repeated(KEY_Q)) angle.set(angle.value - 1);
                if (ui::repeated(KEY_E)) angle.set(angle.value + 1);
                if (ui::repeated(KEY_Z)) phase.set(phase.value - 1);
                if (ui::repeated(KEY_X)) phase.set(phase.value + 1);
                if (IsKeyPressed(KEY_I)) {burn.set(100); angle.set(0); phase.set(0);}
            }
        }

        if (ready && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (ui::hit(DEPARTURE_BUTTON)) {
                planetMenu = planetMenu == PlanetMenu::Departure ? PlanetMenu::None : PlanetMenu::Departure;
            }

            else if (ui::hit(DESTINATION_BUTTON)) {
                planetMenu = planetMenu == PlanetMenu::Destination ? PlanetMenu::None : PlanetMenu::Destination;
            }

            else if (planetMenu != PlanetMenu::None) {
                const bool selectingDeparture = planetMenu == PlanetMenu::Departure;

                const Rectangle anchor = selectingDeparture ? DEPARTURE_BUTTON : DESTINATION_BUTTON;

                const auto selected = ui::planetOptionAtMouse(anchor);

                const std::size_t excluded = selectingDeparture ? destinationIndex : departureIndex;

                if (!selected.has_value()) {
                    planetMenu = PlanetMenu::None;
                }

                else if (selected.value() != excluded) {
                    if (selectingDeparture) {
                        departureIndex = selected.value();
                    } else {
                        destinationIndex = selected.value();
                    }

                    planetMenu = PlanetMenu::None;
                }
            }

            config.r1 = physics::planets[departureIndex].orbitalRadius;
            config.r2 = physics::planets[destinationIndex].orbitalRadius;
        }

        if (!keyboardBlocked && IsKeyPressed(KEY_ESCAPE)) {
            planetMenu = PlanetMenu::None;
        }

        if (ready) {
            using simulation::TerminationMode;

            auto& termination = config.termination;

            const bool mousePressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

            if ((mousePressed && ui::hit(MODE_BUTTON)) || (!keyboardBlocked && IsKeyPressed(KEY_M))) {
                termination.mode = nextTerminationMode(termination.mode);
            }

            double* duration = nullptr;

            if (termination.mode == TerminationMode::FixedDuration) {
                duration = &termination.fixedDuration;
            }

            else if (termination.mode == TerminationMode::ClosestApproach) {
                duration = &termination.searchLimit;
            }

            if (duration != nullptr && mousePressed) {
                if (ui::hit(DURATION_MINUS)) {
                    *duration -= 30.0 * DAY;
                }

                if (ui::hit(DURATION_PLUS)) {
                    *duration += 30.0 * DAY;
                }

                *duration = std::clamp(
                    *duration,
                    DAY,
                    36525.0 * DAY
                );
            }
        }

        if (ready) {
            syncParameters();
            
            const auto& activeConfig = sim.getConfig();
            const auto& activeParameters = activeConfig.parameters;
            const bool configurationChanged = config.r1 != activeConfig.r1 ||
                                            config.r2 != activeConfig.r2 ||
                                            parameters.burnMultiplier != activeParameters.burnMultiplier ||
                                            parameters.burnAngle != activeParameters.burnAngle ||
                                            parameters.phaseOffset != activeParameters.phaseOffset ||
                                            timeStep != activeConfig.timeStep ||
                                            config.termination.mode != activeConfig.termination.mode ||
                                            config.termination.fixedDuration != activeConfig.termination.fixedDuration ||
                                            config.termination.searchLimit != activeConfig.termination.searchLimit;
            
            if (configurationChanged) {
                rebuildSimulation();
            }
        }

        const bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

        if ((click && ui::hit(RESET)) || (!keyboardBlocked && IsKeyPressed(KEY_R))) reset();
        else if ((click && ui::hit(PLAY)) || (!keyboardBlocked && IsKeyPressed(KEY_SPACE))) togglePlayback();
        else if ((click && ui::hit(STOP)) || (!keyboardBlocked && IsKeyPressed(KEY_S))) stop();

        if (playback == Playback::Running) {
            accumulator += static_cast<double>(GetFrameTime()) * simulationSpeed * DAY;

            while (!sim.isFinished()) {
                double requiredStep = sim.getConfig().timeStep;

                const auto timeLimit = sim.getTimeLimit();

                if (timeLimit.has_value()) {
                    requiredStep = std::min(
                        requiredStep,
                        timeLimit.value() - sim.getElapsedTime()
                    );
                }

                if (accumulator < requiredStep) {
                    break;
                }

                const double previousTime = sim.getElapsedTime();

                if (!sim.step()) {
                    break;
                }

                const double actualStep = sim.getElapsedTime() - previousTime;

                accumulator = std::max(0.0, accumulator - actualStep);

                trail.push_back(sim.getSpacecraft().position);
            }

            if (sim.isFinished()) {
                playback = Playback::Complete;

                accumulator = 0.0;
            }
        }

        const auto& state = sim.getSpacecraft();
        const auto& solution = sim.getSolution();
        const auto& metrics = sim.getMetrics();
        const double elapsedTime = sim.getElapsedTime();

        const double r1 = solution.r1;
        const double r2 = solution.r2;

        const float sceneRadius = static_cast<float>(std::max(r1, r2) / AU);

        if (view3D && planetMenu == PlanetMenu::None) {
            orbitCamera3D.update(
                VIEW_RECT,
                keyboardBlocked,
                sceneRadius
            );
        } else {
            orbitCamera3D.cancelDrag();
        }

        const auto departurePosition = physics::circularOrbitPosition(
            r1,
            config.mu,
            0.0,
            elapsedTime
        );

        const double targetPhase = simulation::targetPhaseAngle(
            solution,
            sim.getConfig().parameters
        );

        const auto destinationPosition = sim.getTarget().position;

        if (view3D) {
            
            switch (cameraFocus) {
                case CameraFocus::Free:
                    break;
                case CameraFocus::Sun:
                    orbitCamera3D.target = {
                        0.0f, 0.0f, 0.0f
                    };
                    break;
                case CameraFocus::Departure:
                    orbitCamera3D.target =
                        visualization::toWorld3D(
                            departurePosition
                        );
                    break;
                case CameraFocus::Destination:
                    orbitCamera3D.target =
                        visualization::toWorld3D(
                            destinationPosition
                        );
                    break;
                case CameraFocus::Spacecraft:
                    orbitCamera3D.target =
                        visualization::toWorld3D(
                            state.position
                        );
                    break;
            }
        }

        const double distance = metrics.distanceToTarget;

        const ::Vector2 center{
            VIEW_W / 2.0f + camera.offset.x, 
            VIEW_H / 2.0f + 8.0f + camera.offset.y
        };

        const double baseScale = 220.0 / std::max(r1, r2);
        const double scale = baseScale * camera.zoom;

        auto toScreen = [&] (const physics::Vector2& p) -> ::Vector2 {
            return {
                center.x + static_cast<float>(p.x * scale),
                center.y - static_cast<float>(p.y * scale)
            };
        };

        const bool editable = playback == Playback::Ready;

        const char* status = playback == Playback::Ready ? "READY" :
                    playback == Playback::Running ? "RUNNING" : 
                    playback == Playback::Paused ? "PAUSED" :
                    playback == Playback::Stopped ? "STOPPED" :
                    simulation::terminationReasonToString(sim.getTerminationReason());

        const Color statusColor = playback == Playback::Running ? ui::trajectory : playback == Playback::Paused ? GOLD : ui::muted;

        const Color departureColor = planetColors[departureIndex];
        const Color destinationColor = planetColors[destinationIndex];

        // Pass 1: isolated orbital view. No UI coordinates enter the physics engine.

        BeginTextureMode(target);
        ClearBackground(view3D ? BLACK : ui::viewport);

        double gridIntervalAU = 0.0;

        if (view3D) {
            const Camera3D camera3D = orbitCamera3D.GetCamera();

            if (viewOptions.stars) {
                visualization::drawStarfield(
                    camera3D,

                    VIEW_W,
                    VIEW_H
                );
            }

            visualization::drawScene3D(
                camera3D,
                
                r1,
                r2,

                departurePosition,
                destinationPosition,
                state.position,

                trail,

                departureColor,
                destinationColor,
                ui::trajectory,

                celestial,

                departureIndex,
                destinationIndex,

                elapsedTime,

                viewOptions
            );

            if (viewOptions.labels) {
                const ::Vector2 departureLabel = GetWorldToScreenEx(
                    visualization::toWorld3D(departurePosition),
                    camera3D,
                    VIEW_W,
                    VIEW_H
                );

                const ::Vector2 destinationLabel = GetWorldToScreenEx(
                    visualization::toWorld3D(destinationPosition),
                    camera3D,
                    VIEW_W,
                    VIEW_H
                );

                ui::textAt(
                    font,
                    physics::planets[departureIndex].name,
                    departureLabel.x + 10,
                    departureLabel.y - 8,
                    16,
                    departureColor
                );

                ui::textAt(
                    font,
                    physics::planets[destinationIndex].name,
                    destinationLabel.x + 10,
                    destinationLabel.y - 8,
                    16,
                    destinationColor
                );
            }
        }
        else {
            // Implementation of new grid-drawing system for the viewport
            if (viewOptions.grid) {
                gridIntervalAU = visualization::drawWorldGrid(
                    center,
                    scale,
                    VIEW_W,
                    VIEW_H
                );
            }

            if (viewOptions.orbits) {
                drawOrbit(
                    center,
                    static_cast<float>(r1 * scale),
                    departureColor
                );

                drawOrbit(
                    center,
                    static_cast<float>(r2 * scale),
                    destinationColor
                );
            }

            // Dashed analytical reference: eccentric anomaly from departure to arrival.

            if (viewOptions.reference) {
                const double a = solution.semiMajorAxis, b = std::sqrt(r1 * r2), cx = (r1 - r2) / 2;

                for(int i = 0; i < 120; i += 2) {
                    const double t1 = PI * i / 120, t2 = PI * (i + 1) / 120;

                    DrawLineEx(
                        toScreen(
                            {cx + a * std::cos(t1), b * std::sin(t1)}
                        ),
                        toScreen(
                            {cx + a * std::cos(t2), b * std::sin(t2)}
                        ),
                        1.3f,
                        Color{133, 137, 152, 255}
                    );
                }
            }

            if (viewOptions.trail) for(std::size_t i = 1; i < trail.size(); ++i) DrawLineEx(toScreen(trail[i - 1]), toScreen(trail[i]), 1.7f, ui::trajectory);

            const auto departureScreen = toScreen(departurePosition);
            const auto destinationScreen = toScreen(destinationPosition);
            const auto spacecraftScreen = toScreen(state.position);

            const float bodyScale = static_cast<float>(std::sqrt(camera.zoom));

            DrawCircleV(center, 13.0f * bodyScale, GOLD);

            DrawCircleV(departureScreen, 7.0f * bodyScale, departureColor);
            DrawCircleV(destinationScreen, 6.0f * bodyScale, destinationColor);
            DrawCircleV(spacecraftScreen, 4.0f, WHITE);

            if (viewOptions.labels) {
                ui::textAt(
                    font,
                    physics::planets[departureIndex].name,
                    departureScreen.x + 10,
                    departureScreen.y - 8,
                    15,
                    departureColor
                );

                ui::textAt(
                    font,
                    physics::planets[destinationIndex].name,
                    destinationScreen.x + 10,
                    destinationScreen.y - 8,
                    15,
                    destinationColor
                );
            }

            DrawRectangle(0, 0, VIEW_W, 39, Color{10, 15, 25, 240});
        }

        ui::textAt(
            font,
            view3D ? "HELIOCENTRIC / 3D" : "HELIOCENTRIC / 2D",
            14,
            12,
            15,
            ui::muted
        );

        ui::right(font, status, VIEW_W - 14, 12, 15, statusColor);

        if (!view3D && viewOptions.grid) {
            ui::centered(
                font,
                "Grid: " + ui::number(gridIntervalAU, 0) + " AU",
                VIEW_W / 2.0f,
                10,
                16,
                ui::muted
            );
        }

        else if (view3D) {
                std::string focusName;

                switch (cameraFocus) {
                    case CameraFocus::Free:
                        focusName = "Free";
                        break;
                    case CameraFocus::Sun:
                        focusName = "Sun";
                        break;
                    case CameraFocus::Departure:
                        focusName = physics::planets[departureIndex].name;
                        break;
                    case CameraFocus::Destination:
                        focusName = physics::planets[destinationIndex].name;
                        break;
                    case CameraFocus::Spacecraft:
                        focusName = "Spacecraft";
                        break;
                }

                ui::centered(
                    font,
                    "Focus: " + focusName,
                    VIEW_W / 2.0f,
                    10,
                    16,
                    ui::muted
                );
            }

        DrawRectangle(0, VIEW_H - 45, VIEW_W, 45, Color{10, 15, 25, 240});

        ui::textAt(font, "Speed: " + ui::number(state.velocity.norm() / KM, 4) + " km/s", 14, VIEW_H - 32, 17);

        char dist[100];

        std::snprintf(
            dist,
            sizeof(dist),
            "Distance to %s: %.4e km",
            physics::planets[destinationIndex].name,
            distance / KM
        );

        ui::right(font, dist, VIEW_W - 14, VIEW_H - 32, 17);

        ui::textAt(
            font,
            view3D
                ? "B: Stars | G: Grid | O: Orbits | H: Ref | T: Trail | L: Labels"
                : "G: Grid | O: Orbits | H: Ref | T: Trail | L: Labels",
            14,
            45,
            14,
            ui::muted
        );

        if (showDiagnostics) {
            const Rectangle diagnosticsBounds{
                VIEW_W - 350.0f,
                48.0f,
                336.0f,
                420.0f
            };

            ui::drawDiagnostics(
                font,
                diagnosticsBounds,
                sim
            );
        }

        if (!view3D) {
            const double rulerAU = gridIntervalAU;
            const float rulerWidth = static_cast<float>(rulerAU * AU * scale);

            const float rulerX = 14.0f;
            const float rulerY = VIEW_H - 91.0f;

            if (viewOptions.grid && rulerWidth <= VIEW_W * 0.35f) {
                DrawLineEx(
                    {rulerX, rulerY},
                    {rulerX + rulerWidth, rulerY},
                    2.0f,
                    ui::text
                );

                DrawLineEx(
                    {rulerX, rulerY - 3},
                    {rulerX, rulerY + 5},
                    2.0f,
                    ui::text
                );

                DrawLineEx(
                    {rulerX + rulerWidth, rulerY - 5},
                    {rulerX + rulerWidth, rulerY + 5},
                    2.0f,
                    ui::text
                );

                ui::centered(
                    font,
                    ui::number(rulerAU, 0) + " AU",
                    rulerX + rulerWidth / 2,
                    rulerY - 25,
                    16,
                    ui::text
                );
            }

            ui::right(
                font,
                "Zoom: " + ui::number(camera.zoom, 2) + "x",
                VIEW_W - 14,
                VIEW_H - 65,
                14,
                ui::muted
            );

            ui::textAt(
                font,
                "Scroll: Zoom | RMB: Pan | C: Reset | F3: 3D | F4: Focus",
                14,
                VIEW_H - 65,
                14,
                ui::muted
            );
        } else {
            ui::textAt(
                font,
                "LMB: Rotate | RMB: Pan | Scroll: Zoom | C: Reset | F3: 2D",
                14,
                VIEW_H - 65,
                16, ui::muted
            );

            ui::right(
                font,
                "Zoom: " + ui::number(3.82 * sceneRadius / orbitCamera3D.distance, 2) + "x",
                VIEW_W - 14,
                VIEW_H - 65,
                14,
                ui::muted
            );
        }

        EndTextureMode();

        // Pass 2: user interface and playback toolbar.

        BeginDrawing();

        ClearBackground(ui::shell);

        ui::rounded({20, 20, 1160, 810}, 0.04f, ui::panel, ui::border, 3.0f);

        const char* title = "HOHMANN TRANSFER SIMULATOR";

        for (int dx = -2; dx <= 2; ++dx) {
            for (int dy = -2; dy <= 2; ++dy) {
                if (dx * dx + dy * dy <= 5) DrawTextEx(titleFont, title, {46.0f + dx, 44.0f + dy}, 30, 2, Color{70, 30, 119, 255});
            }
        }

        DrawTextEx(titleFont,title,{46,44},30,2,ui::text);

        const auto& termination = config.termination;

        ui::textButton(
            DEPARTURE_BUTTON,
            font,
            std::string(physics::planets[departureIndex].name) + " v",
            editable
        );

        ui::textButton(
            DESTINATION_BUTTON,
            font,
            std::string(physics::planets[destinationIndex].name) + " v",
            editable
        );

        ui::centered(
            font,
            "DEPARTURE",
            640, 83, 13,
            ui::muted
        );

        ui::centered(
            font,
            "DESTINATION",
            790, 83, 13,
            ui::muted
        );

        ui::textButton(
            MODE_BUTTON,
            font,
            terminationModeLabel(termination.mode),
            editable
        );

        using simulation::TerminationMode;

        if (termination.mode == TerminationMode::FixedDuration || termination.mode == TerminationMode::ClosestApproach) {
            const bool fixed = termination.mode == TerminationMode::FixedDuration;

            const double duration = fixed ? termination.fixedDuration : termination.searchLimit;

            ui::textButton(
                DURATION_MINUS, font, "-", editable
            );

            ui::textButton(
                DURATION_PLUS, font, "+", editable
            );

            const std::string label = fixed ? "Duration: " : "Search limit:";

            ui::centered(
                font,
                label + ui::number(duration / DAY, 0) + " days",
                1010,
                83,
                15,
                ui::muted
            );
        } else {
            const std::string description = termination.mode == TerminationMode::Nominal ? ui::number(solution.transferTime / DAY, 4) + " days" : "No time limit";

            ui::centered(
                font,
                description,
                1010,
                83,
                15,
                ui::muted
            );
        }

        ui::rounded({44, 112, 254, 153}, 0.07f, ui::panel, ui::border);

        ui::textAt(font, "Departure delta-v", 56, 125, 18, ui::muted);

        ui::right(font, ui::number(std::abs(solution.deltaV1 * parameters.burnMultiplier) / KM, 4) + " km/s", 286, 151, 24);

        ui::textAt(font, "Planetary phase", 56, 197, 18, ui::muted);

        ui::right(font, ui::number(std::remainder(targetPhase, 2 * PI) * RAD_TO_DEG, 3) + " deg", 286, 223, 24);

        burn.draw(font, editable); 
        angle.draw(font, editable); 
        phase.draw(font, editable);

        ui::centered(font, "200%", 85, 277, 14, ui::muted);
        ui::centered(font, "0%", 85, 638, 14, ui::muted);
        ui::centered(font, "+30", 173, 323, 15, ui::muted);
        ui::centered(font, "-30", 173, 627, 15, ui::muted);
        ui::centered(font, "+180", 262, 323, 15, ui::muted);
        ui::centered(font, "-180", 262, 627, 15, ui::muted);

        DrawTextPro(font, "BURN DIRECTION", {141, 600}, {0, 0}, -90, 14, 1, ui::muted);
        DrawTextPro(font, "PLANETARY PHASE OFFSET", {229, 600}, {0, 0}, -90, 14, 1, ui::muted);

        ui::centered(font, "Burn %", 85, 704, 14, ui::muted);
        ui::centered(font, "Angle", 173, 704, 14, ui::muted);
        ui::centered(font, "Phase", 262, 704, 14, ui::muted);
        
        ui::centered(font, editable ? "I: Restore ideal" : "Reset to edit parameters", 171, 744, 15, ui::muted);
        ui::centered(font, editable ? "Drag or type values" : "Mission settings locked", 171, 765, 14, ui::muted);

        ui::rounded(VIEW_FRAME, 0.04f, ui::purpleDark, ui::purple, 3.0f);

        DrawTexturePro(target.texture, {0, 0, static_cast<float>(VIEW_W), -static_cast<float>(VIEW_H)}, VIEW_RECT, {0, 0}, 0, WHITE);

        // Playback speed and time step are readouts, not text entry fields.
        ui::textAt(font, "PLAYBACK", 332, 718, 13, ui::muted);
        ui::textAt(font, ui::number(simulationSpeed, 0) + " days/s", 332, 737, 20);
        ui::textAt(font, "Up / Down", 332, 763, 13, ui::muted);
        
        ui::right(font, "INTEGRATION STEP", 1150, 718, 13, ui::muted);
        ui::right(font, timeStep >= 3600 ? ui::number(timeStep / 3600, 2) + " h" : ui::number(timeStep / 60, 1) + " min", 1150, 737, 20);
        ui::right(font, editable ? "[ / ]   Before launch" : "Reset to change", 1150, 763, 13, ui::muted);

        ui::transport(RESET, ui::TransportIcon::Reset);

        ui::transport(
            PLAY, 
            playback == Playback::Running ? ui::TransportIcon::Pause : ui::TransportIcon::Play,
            true,
            playback != Playback::Complete && playback != Playback::Stopped
        );

        ui::transport(
            STOP,
            ui::TransportIcon::Stop, 
            false,
            playback == Playback::Running || playback == Playback::Paused
        );

        ui::centered(font, "R", 673, 773, 12, ui::muted);
        ui::centered(font, "SPACE", 742, 781, 12, ui::muted);
        ui::centered(font, "S", 811, 773, 12, ui::muted);
        
        Rectangle progress{332, 799, 818, 5};

        DrawRectangleRounded(
            progress, 1.0f, 8, ui::field
        );

        const auto timeLimit = sim.getTimeLimit();

        if (timeLimit.has_value()) {
            const double limit = timeLimit.value();

            const float fraction = static_cast<float>(
                std::clamp(
                    elapsedTime / limit,
                    0.0,
                    1.0
                )
            );

            if (fraction > 0.0f) {
                DrawRectangleRec(
                    {
                        progress.x,
                        progress.y,
                        progress.width * fraction,
                        progress.height
                    },
                    ui::purple
                );
            }

            ui::centered(
                font,
                ui::number(elapsedTime / DAY) + " / " + ui::number(limit / DAY) + " days",
                741,
                808,
                14,
                ui::muted
            );
        } else {
            ui::centered(
                font,
                ui::number(elapsedTime / DAY) + " days elapsed - Free propagation",
                741,
                808,
                14,
                ui::muted
            );
        }

        if (playback != Playback::Ready) {
            planetMenu = PlanetMenu::None;
        }

        if (planetMenu == PlanetMenu::Departure) {
            ui::drawPlanetDropdown(
                font,
                DEPARTURE_BUTTON,
                departureIndex,
                destinationIndex,
                planetColors
            );
        }

        else if (planetMenu == PlanetMenu::Destination) {
            ui::drawPlanetDropdown(
                font,
                DESTINATION_BUTTON,
                destinationIndex,
                departureIndex,
                planetColors
            );
        }

        EndDrawing();
    }

    if (ownsFont) UnloadFont(font);

    celestial.unload();

    UnloadRenderTexture(target);
    CloseWindow();

    return 0;
}

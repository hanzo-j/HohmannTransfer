#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "physics/Constants.hpp"
#include "physics/Hohmann.hpp"
#include "physics/Integrator.hpp"
#include "physics/CircularOrbit.hpp"

#include "simulation/Mission.hpp"

#include "raylib.h"
#include "ui/Controls.hpp"

namespace {
    using namespace physics::constants;

    constexpr int WIDTH = 1200, HEIGHT = 850;
    constexpr int VIEW_W = 826, VIEW_H = 570;

    constexpr Rectangle VIEW_FRAME{320,112,842,586};
    constexpr Rectangle VIEW_RECT{328,120,826,570};
    constexpr Rectangle RESET{650,723,46,46};
    constexpr Rectangle PLAY{708,712,68,68};
    constexpr Rectangle STOP{788,723,46,46};

    enum class Playback { Ready, Running, Paused, Complete, Stopped };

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
}

int main() {
    const double r1 = AU, r2 = 1.524 * AU;
    const auto solution = physics::calculateHohmann(r1, r2, MU_SUN);

    simulation::MissionParameters parameters{};

    physics::OrbitalState state = simulation::initialState(solution, parameters);

    double elapsedTime = 0.0, accumulator = 0.0, simulationSpeed = 30.0, timeStep = DAY / 24.0;

    Playback playback = Playback::Ready;

    std::vector<physics::Vector2> trail{state.position};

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

    SetTextureFilter(target.texture,TEXTURE_FILTER_BILINEAR);

    Font titleFont = GetFontDefault();
    Font font = GetFontDefault();

    bool ownsFont = false;

    const char* fontPath = "assets/fonts/Interface.ttf";

    if (!FileExists(fontPath)) fontPath = "C:/Windows/Fonts/segoeui.ttf";

    if(FileExists(fontPath)) {
        Font candidate = LoadFontEx(fontPath, 32, nullptr, 0);

        if(candidate.texture.id != 0 && candidate.texture.id != titleFont.texture.id) {
            font = candidate; 
            ownsFont=true;
            SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
        }
    }

    auto syncParameters = [&] {
        parameters.burnMultiplier = burn.value / 100.0;
        parameters.burnAngle = angle.value * DEG_TO_RAD;
        parameters.phaseOffset = phase.value * DEG_TO_RAD;
    };

    auto reset = [&] {
        syncParameters();

        state = simulation::initialState(solution, parameters);

        elapsedTime = 0.0; 
        accumulator = 0.0;

        playback = Playback::Ready;

        trail.assign(1, state.position);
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

        if (!keyboardBlocked) {
            if (ui::repeated(KEY_UP)) simulationSpeed = std::min(240.0, simulationSpeed * 2.0);
            if (ui::repeated(KEY_DOWN)) simulationSpeed = std::max(1.0, simulationSpeed / 2.0);

            if(ready) {
                if(ui::repeated(KEY_LEFT_BRACKET)) timeStep=std::max(450.0,timeStep/2.0);
                if(ui::repeated(KEY_RIGHT_BRACKET)) timeStep=std::min(48.0*3600,timeStep*2.0);
                if(ui::repeated(KEY_A)) burn.set(burn.value-1);
                if(ui::repeated(KEY_D)) burn.set(burn.value+1);
                if(ui::repeated(KEY_Q)) angle.set(angle.value-1);
                if(ui::repeated(KEY_E)) angle.set(angle.value+1);
                if(ui::repeated(KEY_Z)) phase.set(phase.value-1);
                if(ui::repeated(KEY_X)) phase.set(phase.value+1);
                if(IsKeyPressed(KEY_I)) {burn.set(100);angle.set(0);phase.set(0);}
            }
        }

        if(ready) {
            syncParameters();
            state=simulation::initialState(solution,parameters);
            trail.assign(1,state.position);
        }

        const bool click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if((click&&ui::hit(RESET))||(!keyboardBlocked&&IsKeyPressed(KEY_R))) reset();
        else if((click&&ui::hit(PLAY))||(!keyboardBlocked&&IsKeyPressed(KEY_SPACE))) togglePlayback();
        else if((click&&ui::hit(STOP))||(!keyboardBlocked&&IsKeyPressed(KEY_S))) stop();

        if(playback==Playback::Running) {
            accumulator+=static_cast<double>(GetFrameTime())*simulationSpeed*DAY;
            while(elapsedTime<solution.transferTime) {
                const double remaining=solution.transferTime-elapsedTime;
                const double dt=std::min(timeStep,remaining);
                if(accumulator<dt) break;
                state=physics::rk4Step(state,dt,MU_SUN);
                elapsedTime=dt==remaining?solution.transferTime:elapsedTime+dt;
                accumulator-=dt;
                trail.push_back(state.position);
            }
            if(elapsedTime>=solution.transferTime) {playback=Playback::Complete;accumulator=0.0;}
        }

        const auto earth=physics::circularOrbitPosition(r1,MU_SUN,0,elapsedTime);
        const double targetPhase=simulation::targetPhaseAngle(solution,parameters);
        const auto mars=physics::circularOrbitPosition(r2,MU_SUN,targetPhase,elapsedTime);
        const double distance=(state.position-mars).norm();
        const ::Vector2 center{VIEW_W/2.0f,VIEW_H/2.0f+8};
        const double scale=220.0/r2;
        auto toScreen=[&](const physics::Vector2& p)->::Vector2 {
            return {center.x+static_cast<float>(p.x*scale),center.y-static_cast<float>(p.y*scale)};
        };
        const bool editable=playback==Playback::Ready;
        const char* status=playback==Playback::Ready?"READY":playback==Playback::Running?"RUNNING":playback==Playback::Paused?"PAUSED":playback==Playback::Stopped?"STOPPED":"SIMULATION COMPLETE";
        const Color statusColor=playback==Playback::Running?ui::trajectory:playback==Playback::Paused?GOLD:ui::muted;

        // Pass 1: isolated orbital view. No UI coordinates enter the physics engine.
        BeginTextureMode(target);
        ClearBackground(ui::viewport);
        for(int x=13;x<VIEW_W;x+=40) DrawLine(x,0,x,VIEW_H,Color{20,28,40,255});
        for(int y=13;y<VIEW_H;y+=40) DrawLine(0,y,VIEW_W,y,Color{20,28,40,255});
        drawOrbit(center,static_cast<float>(r1*scale),ui::earth);
        drawOrbit(center,static_cast<float>(r2*scale),ui::mars);
        // Dashed analytical reference: eccentric anomaly from departure to arrival.
        const double a=solution.semiMajorAxis, b=std::sqrt(r1*r2), cx=(r1-r2)/2;
        for(int i=0;i<120;i+=2) {
            const double t1=PI*i/120, t2=PI*(i+1)/120;
            DrawLineEx(toScreen({cx+a*std::cos(t1),b*std::sin(t1)}),toScreen({cx+a*std::cos(t2),b*std::sin(t2)}),1.3f,Color{133,137,152,255});
        }
        for(std::size_t i=1;i<trail.size();++i) DrawLineEx(toScreen(trail[i-1]),toScreen(trail[i]),1.7f,ui::trajectory);
        DrawCircleV(center,13,GOLD);
        const auto ep=toScreen(earth), mp=toScreen(mars), sp=toScreen(state.position);
        DrawCircleV(ep,7,ui::earth); DrawCircleV(mp,6,ui::mars); DrawCircleV(sp,4,WHITE);
        ui::textAt(font,"Earth",ep.x+10,ep.y-8,15,ui::earth);
        ui::textAt(font,"Mars",mp.x+10,mp.y-8,15,ui::mars);
        DrawRectangle(0,0,VIEW_W,39,Color{10,15,25,240});
        ui::textAt(font,"HELIOCENTRIC / INERTIAL",14,12,15,ui::muted);
        ui::right(font,status,VIEW_W-14,12,15,statusColor);
        DrawRectangle(0,VIEW_H-45,VIEW_W,45,Color{10,15,25,240});
        ui::textAt(font,"Speed: "+ui::number(state.velocity.norm()/KM,4)+" km/s",14,VIEW_H-32,17);
        char dist[80]; std::snprintf(dist,sizeof(dist),"Distance to Mars: %.4e km",distance/KM);
        ui::right(font,dist,VIEW_W-14,VIEW_H-32,17);
        EndTextureMode();

        // Pass 2: user interface and playback toolbar.
        BeginDrawing();
        ClearBackground(ui::shell);
        ui::rounded({20,20,1160,810},0.04f,ui::panel,ui::border,3.0f);
        const char* title="HOHMANN TRANSFER SIMULATOR";
        for(int dx=-2;dx<=2;++dx) for(int dy=-2;dy<=2;++dy)
            if(dx*dx+dy*dy<=5) DrawTextEx(titleFont,title,{46.0f+dx,44.0f+dy},30,2,Color{70,30,119,255});
        DrawTextEx(titleFont,title,{46,44},30,2,ui::text);
        ui::rounded({44,112,254,153},0.07f,ui::panel,ui::border);
        ui::textAt(font,"Departure delta-v",56,125,18,ui::muted);
        ui::right(font,ui::number(std::abs(solution.deltaV1*parameters.burnMultiplier)/KM,4)+" km/s",286,151,24);
        ui::textAt(font,"Planetary phase",56,197,18,ui::muted);
        ui::right(font,ui::number(std::remainder(targetPhase,2*PI)*RAD_TO_DEG,3)+" deg",286,223,24);
        burn.draw(font,editable); angle.draw(font,editable); phase.draw(font,editable);
        ui::centered(font,"200%",85,277,14,ui::muted);
        ui::centered(font,"0%",85,638,14,ui::muted);
        ui::centered(font,"+30",173,323,15,ui::muted);
        ui::centered(font,"-30",173,627,15,ui::muted);
        ui::centered(font,"+180",262,323,15,ui::muted);
        ui::centered(font,"-180",262,627,15,ui::muted);
        DrawTextPro(font,"BURN DIRECTION",{141,600},{0,0},-90,14,1,ui::muted);
        DrawTextPro(font,"PLANETARY PHASE OFFSET",{229,600},{0,0},-90,14,1,ui::muted);
        ui::centered(font,"Burn %",85,704,14,ui::muted);
        ui::centered(font,"Angle",173,704,14,ui::muted);
        ui::centered(font,"Phase",262,704,14,ui::muted);
        ui::centered(font,editable?"I: Restore ideal":"Reset to edit parameters",171,744,15,ui::muted);
        ui::centered(font,editable?"Drag or type values":"Mission settings locked",171,765,14,ui::muted);

        ui::rounded(VIEW_FRAME,0.04f,ui::purpleDark,ui::purple,3.0f);
        DrawTexturePro(target.texture,{0,0,static_cast<float>(VIEW_W),-static_cast<float>(VIEW_H)},VIEW_RECT,{0,0},0,WHITE);
        // Playback speed and time step are readouts, not text entry fields.
        ui::textAt(font,"PLAYBACK",332,718,13,ui::muted);
        ui::textAt(font,ui::number(simulationSpeed,0)+" days/s",332,737,20);
        ui::textAt(font,"Up / Down",332,763,13,ui::muted);
        ui::right(font,"INTEGRATION STEP",1150,718,13,ui::muted);
        ui::right(font,timeStep>=3600?ui::number(timeStep/3600,2)+" h":ui::number(timeStep/60,1)+" min",1150,737,20);
        ui::right(font,editable?"[ / ]   Before launch":"Reset to change",1150,763,13,ui::muted);
        ui::transport(RESET,ui::TransportIcon::Reset);
        ui::transport(PLAY,playback==Playback::Running?ui::TransportIcon::Pause:ui::TransportIcon::Play,true,playback!=Playback::Complete&&playback!=Playback::Stopped);
        ui::transport(STOP,ui::TransportIcon::Stop,false,playback==Playback::Running||playback==Playback::Paused);
        ui::centered(font,"R",673,773,12,ui::muted);
        ui::centered(font,"SPACE",742,781,12,ui::muted);
        ui::centered(font,"S",811,773,12,ui::muted);
        Rectangle progress{332,799,818,5};
        DrawRectangleRounded(progress,1,8,ui::field);
        const float fraction=static_cast<float>(std::clamp(elapsedTime/solution.transferTime,0.0,1.0));
        if(fraction>0) DrawRectangleRec({progress.x,progress.y,progress.width*fraction,progress.height},ui::purple);
        ui::centered(font,ui::number(elapsedTime/DAY)+" / "+ui::number(solution.transferTime/DAY)+" days",741,808,14,ui::muted);
        EndDrawing();
    }
    if(ownsFont) UnloadFont(font);
    UnloadRenderTexture(target);
    CloseWindow();

    return 0;
}

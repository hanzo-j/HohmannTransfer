#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <string>

#include "Theme.hpp"

namespace ui {
    inline constexpr float textSpacing = 0.5f;

    inline std::string number(double v, int precision = 2) {
        char buf[80];
        std::snprintf(buf, sizeof(buf), "%.*f", precision, v);
        return buf;
    }

    inline void textAt(
        Font font, 
        const std::string& s, 
        float x, 
        float y, 
        float size, 
        Color color = text
    ) {
        DrawTextEx(
            font,
            s.c_str(),
            {
                std::round(x),
                std::round(y)
            },
            size,
            textSpacing,
            color
        );
    }

    inline void centered(
        Font font, 
        const std::string& s, 
        float x, 
        float y, 
        float size, 
        Color color = text
    ) {
        const auto m = MeasureTextEx(
            font, 
            s.c_str(), 
            size, 
            textSpacing
        );

        textAt(
            font,
            s,
            x - m.x / 2,
            y,
            size,
            color
        );
    }

    inline void right(
        Font font, 
        const std::string& s, 
        float x, 
        float y, 
        float size, 
        Color color = text
    ) {
        const auto m = MeasureTextEx(
            font,
            s.c_str(),
            size,
            textSpacing
        );

        textAt(
            font,
            s,
            x - m.x,
            y,
            size,
            color
        );
    }

    inline bool hit(Rectangle r) { 
        return CheckCollisionPointRec(GetMousePosition(),r); 
    }

    inline bool repeated(int key) { 
        return IsKeyPressed(key) || IsKeyPressedRepeat(key); 
    }

    inline void rounded(Rectangle r, float roundness, Color fill, Color stroke, float thickness=1.0f) {
        DrawRectangleRounded(r,roundness,12,fill);
        DrawRectangleRoundedLinesEx(r,roundness,12,thickness,stroke);
    }

    inline void textButton(
        Rectangle bounds,
        Font font,
        const std::string& label,
        bool enabled = true
    ) {
        const bool hovered = enabled && hit(bounds);

        const Color background = hovered ? purpleDark : field;

        rounded(
            bounds,
            0.2f,
            background,
            hovered ? purple : border
        );

        centered(
            font,
            label,
            bounds.x + bounds.width / 2.0f,
            bounds.y + (bounds.height - 16.0f) / 2.0f,
            16.0f,
            enabled ? text : muted
        );
    }

    // Values are stored in display units: percent or degrees.
    struct ParameterControl {
        Rectangle track;
        Rectangle fieldRect;

        double low, high, value;

        bool throttle = false;

        int precision = 2;

        bool dragging = false;
        bool editing = false;
        bool selectAll = false;

        std::string draft;

        ParameterControl(Rectangle t, Rectangle f, double lo, double hi, double initial, bool isThrottle = false)
            : track(t), fieldRect(f), low(lo), high(hi), value(initial), throttle(isThrottle) {}

        void finish(bool commit) {
            if (editing && commit) {
                char* end = nullptr;
                const double parsed = std::strtod(draft.c_str(), &end);
                if (end != draft.c_str() && *end == '\0' && std::isfinite(parsed))
                    value = std::clamp(parsed,low,high);
            }

            editing = false;
            selectAll = false;
        }

        void set(double v) { value = std::clamp(v,low,high); }

        // Call once per frame. Field focus and drag capture are independent of rendering.
        void update(bool enabled) {
            if (!enabled) { 
                dragging = false; 
                finish(false); 
                return; 
            }

            const bool press = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

            if (press) {
                if (hit(fieldRect)) {
                    if (!editing) { 
                        editing=true; 
                        draft=number(value,precision); 
                        selectAll=true; 
                    }
                } else {
                    finish(true);
                }

                Rectangle area{track.x-13,track.y-13,track.width+26,track.height+26};

                if (hit(area)) dragging=true;
            }

            if (dragging) {
                const float pad = throttle ? track.width*0.5f : 0.0f;
                const double t=std::clamp(static_cast<double>((track.y+track.height-pad-GetMouseY())/(track.height-2*pad)),0.0,1.0);

                set(std::round((low+t*(high-low))*100.0)/100.0);

                if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) dragging=false;
            }

            if (!editing) return;

            if ((IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL)) && IsKeyPressed(KEY_A)) selectAll=true;

            if (IsKeyPressed(KEY_ESCAPE)) { 
                finish(false); 
                return; 
            }

            if (IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_KP_ENTER)) { 
                finish(true); 
                return; 
            }

            if (repeated(KEY_BACKSPACE)) {
                if (selectAll) draft.clear();
                else if (!draft.empty()) draft.pop_back();
                selectAll = false;
            }

            for (int c=GetCharPressed(); c!=0; c=GetCharPressed()) {
                if ((c>='0' && c<='9') || c=='.' || c=='-' || c=='+') {
                    if (selectAll) draft.clear();
                    selectAll = false;
                    if (draft.size()<12) draft.push_back(static_cast<char>(c));
                }
            }
        }

        void draw(Font font, bool enabled) const {
            const float x = track.x + track.width / 2;
            const float pad = throttle ? track.width / 2 : 0.0f;
            const float y = track.y + track.height - pad - static_cast<float>((value - low) / (high - low)) * (track.height - 2 * pad);
            
            if (throttle) {
                rounded(track, 1.0f, Color{54, 54, 56, 255}, border, 2.5f);

                // Scanline capsule: clipped gradient without a shader or external texture.
                const float radius = track.width / 2 - 3;
                const float top = track.y + track.width / 2;
                const float bottom = track.y + track.height - track.width / 2;

                const int first = static_cast<int>(std::ceil(std::max(y, top - radius)));
                const int last = static_cast<int>(std::floor(bottom + radius));

                for (int row = first; row <= last; ++row) {
                    const float yy = static_cast<float>(row);
                    const float dy = yy < top ? top - yy : std::max(0.0f, yy - bottom);

                    const float half = std::sqrt(std::max(0.0f, radius * radius - dy * dy));

                    const float t = std::clamp((yy - track.y) / track.height, 0.0f, 1.0f);

                    const Color c = t < 0.5f ? 
                        ColorLerp(Color{75, 195, 20, 255}, Color{255, 167, 0, 255}, t * 2) :
                        ColorLerp(Color{255, 167, 0, 255}, Color{198, 15, 18, 255}, (t - 0.5f) * 2);
                    
                    DrawLineEx({x - half, yy}, {x + half, yy}, 1.1f, c);
                }

                const float nominal = track.y + track.height / 2;

                DrawLineEx({track.x - 6, nominal}, {track.x + track.width + 6, nominal}, 1.3f, text);

                DrawCircleV({x, y}, radius, enabled ? Color{224, 224, 229, 255} : muted);
            } else {
                DrawLineEx({x, track.y}, {x, track.y + track.height}, 4, Color{98, 98, 102, 255});
                DrawLineEx({x, track.y}, {x, track.y + track.height}, 1, Color{168, 168, 172, 255});

                Rectangle handle{x - 13, y - 20, 26, 40};

                rounded(handle, 0.25f, Color{52, 52, 58, 255}, enabled ? border : muted, 1.5f);

                for(int i = -1; i <= 1; ++i) DrawLineEx({x - 8, y + i * 8.0f}, {x + 8, y + i * 8.0f}, 1.7f, Color{20, 20, 24, 255});
            }

            rounded(fieldRect, 0.18f, field, editing ? purple : border, editing ? 2.0f : 1.0f);

            const std::string shown = editing ? draft : number(value, precision);

            BeginScissorMode(
                static_cast<int>(fieldRect.x + 3),
                static_cast<int>(fieldRect.y + 2),
                static_cast<int>(fieldRect.width - 6),
                static_cast<int>(fieldRect.height - 4)
            );

            if (editing && selectAll) DrawRectangleRec({fieldRect.x + 3, fieldRect.y + 4, fieldRect.width - 6, fieldRect.height - 8}, purpleDark);

            centered(font, shown + (editing && !selectAll ? "|" : ""), fieldRect.x + fieldRect.width / 2, fieldRect.y + 7, 18.0f, enabled ? text : muted);

            EndScissorMode();
        }
    };

    enum class TransportIcon { Reset, Play, Pause, Stop };

    inline void transport(Rectangle r, TransportIcon icon, bool primary = false, bool enabled = true) {
        const bool hovered = enabled && hit(r);

        const Color bg = primary ? (hovered ? purple : purpleDark) : (hovered ? Color{46, 46, 53, 255} : field);

        rounded(r, 1.0f, bg, primary ? purple : border, primary ? 2.0f : 1.0f);

        const float x = r.x + r.width / 2, y = r.y + r.height / 2;

        const Color ink = enabled ? text : muted;

        switch(icon) {
            case TransportIcon::Play:
                DrawTriangle(
                    {x - 7, y - 12},
                    {x - 7, y + 12},
                    {x + 12, y},
                    ink
                );
                break;
            case TransportIcon::Pause:
                DrawRectangleRec(
                    {x - 9, y - 11, 6, 22},
                    ink
                ); 
                
                DrawRectangleRec(
                    {x + 3, y - 11, 6, 22},
                    ink
                ); 
                break;
            case TransportIcon::Stop:
                DrawRectangleRec(
                    {x - 8, y - 8, 16, 16}, 
                    ink
                ); 
                break;
            case TransportIcon::Reset:
                for (int i = 0; i < 28; ++i) {
                    const float a = (-40 + i * 10) * 3.14159265f / 180.0f;
                    const float b = a + 10 * 3.14159265f / 180.0f;

                    DrawLineEx(
                        {x + 9 * std::cos(a), y + 9 * std::sin(a)},
                        {x + 9 * std::cos(b), y + 9 *std::sin(b)},
                        2,
                        ink);
                }

                DrawTriangle({x - 10, y - 10}, {x - 10, y + 1}, {x + 1, y - 4}, ink); 
                break;
        }
    }
}

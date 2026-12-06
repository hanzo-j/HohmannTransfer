#pragma once

#include "raylib.h"

namespace visualization {
    struct ViewOptions {
        bool stars = true;
        bool grid = true;
        bool orbits = true;
        bool reference = true;
        bool trail = true;
        bool labels = true;

        void update(bool keyboardBlocked) {
            if (keyboardBlocked) {
                return;
            }

            if (IsKeyPressed(KEY_B)) stars = !stars;
            if (IsKeyPressed(KEY_G)) grid = !grid;
            if (IsKeyPressed(KEY_O)) orbits = !orbits;
            if (IsKeyPressed(KEY_H)) reference = !reference;
            if (IsKeyPressed(KEY_T)) trail = !trail;
            if (IsKeyPressed(KEY_L)) labels = !labels;
        }
    };
}
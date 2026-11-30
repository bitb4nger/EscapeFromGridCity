// ESCAPE FROM GRID CITY: build switches. Prefix EGC_.
#pragma once
#include <chgame/Config.h>

#define EGC_VERSION "0.51"
#define EGC_FPS     30          // logic and drawing rate

// The palette slots. The game uses its own sixteen colours (Render.cpp's PALETTE).
enum : uint8_t {
    C_BG = 0,       // the void
    C_GRID,         // floor grid lines (turns red in an alert)
    C_EDGE,         // wall outlines
    C_TOP,          // wall top faces
    C_LEFT,         // wall faces toward +y (front-left)
    C_RIGHT,        // wall faces toward +x (front-right)
    C_PLAYER,
    C_PLAYER_DK,
    C_GUARD,
    C_GUARD_DK,
    C_YELLOW,       // caution, keycard
    C_PURPLE,       // cameras (later)
    C_WHITE,
    C_GRAY,
    C_ALERT,        // alert frame and lasers
    C_EXIT,
};

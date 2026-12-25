#pragma once

#include "Types.hpp"

namespace Minigame {

#define ALL_PLAYERS (-1)

// ov129: a hand or a cross where each player touches the screen. A member of the game.
class PlayerCursors {
public:
    enum Look {
        HAND,
        CROSS,                          // in the player's color
        HAND_WITH_NAME
    };

    enum Mode {
        MOVED_BY_GAME,                  // setPosition()
        FOLLOW_TOUCH,                   // visible while the player touches the screen
        FOLLOW_TOUCH_ACROSS             // the same for one who sits across: turned around, and on the other screen
    };

    struct Cursor {
        u16 x;                          // in pixels
        u16 y;
        u16 lastX;                      // where the stylus was; it moves only by 2 pixels or more
        u16 lastY;
        bool enabled;
        bool visible;
        bool onUpper;
        u8 look;                        // Look
        u8 mode;                        // Mode
        u8 unkD[3];
    };
    CHECK_SIZEOF(Cursor, 0x10);

    Cursor cursors[4];

    void init();                        // all off; MOVED_BY_GAME, HAND
    void reset();                       // all off
    void update();
    void draw();

    // player: 0 to 3 or ALL_PLAYERS.
    void followTouch(s32 player);       // these two: with the CROSS
    void followTouchAcross(s32 player);
    void enable(s32 player);            // ALL_PLAYERS: but not this console's
    void disable(s32 player);
    void setPosition(s32 player, s32 x, s32 y);         // also enables it, but not this console's
    void setLook(s32 look);             // of all

private:
    void updateTouch();
    void disableAll();
};

}

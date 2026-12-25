#pragma once

#include "Nitro/Pad.hpp"

// The touch screens of all consoles, and what they mean for the players: like the buttons in Input.
namespace Touch {

enum { CONSOLE_COUNT = 4, PLAYER_COUNT = 2 };

struct State {
    u8 down;                        // 1 or 0
    u8 changed;                     // since the last frame
    u8 x;                           // pixels
    u8 y;
};

// Something that takes the place of a console's own touch screen. None is ever set.
struct Source {
    u16 unk0;
    u16 unk2;
    TPData data;
};

// A place on the screen: a list ends with id -1.
struct Area {
    s32 id;
    u8 left;
    u8 top;
    u8 right;                       // not included, like bottom
    u8 bottom;
};
CHECK_SIZEOF(Area, 8);

extern u8 localConsoleID;
extern State consoles[CONSOLE_COUNT];
extern const Source* sources[CONSOLE_COUNT];

extern u8 playerX[PLAYER_COUNT];
extern u8 playerChanged[PLAYER_COUNT];
extern u8 playerDown[PLAYER_COUNT];
extern u8 playerY[PLAYER_COUNT];

void initialize();
void update();                      // every frame
void setConsole(s32 consoleID, u8 down, u8 x, u8 y);
void setConsole(s32 consoleID, TPData data);
bool getFirstConsolePressed(u32* consoleID);        // the first one that is touched since this frame
bool getFirstConsoleDown(u32* consoleID);

s32 findArea(const Area* areas, u32 x, u32 y);      // its id, or -1

void updatePlayers();               // called by the scenes that use them
void resetPlayers();

inline bool isPressed(const State& state) { return state.down && state.changed; }
inline bool isPlayerPressed(s32 playerID) { return playerDown[playerID] && playerChanged[playerID]; }

}

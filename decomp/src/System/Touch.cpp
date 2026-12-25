#include "System/Touch.hpp"
#include "Net/Net.hpp"
#include "System/Input.hpp"
#include "System/SoftReset.hpp"

namespace Touch {

u8 localConsoleID;
State consoles[CONSOLE_COUNT];
const Source* sources[CONSOLE_COUNT];
u8 playerX[PLAYER_COUNT];
u8 playerChanged[PLAYER_COUNT];
u8 playerDown[PLAYER_COUNT];
u8 playerY[PLAYER_COUNT];

bool getFirstConsolePressed(u32* consoleID)
{
    for (u32 i = 0; i < CONSOLE_COUNT; i++) {
        if (isPressed(consoles[i])) {
            if (consoleID != NULL)
                *consoleID = i;
            return true;
        }
    }
    return false;
}

bool getFirstConsoleDown(u32* consoleID)
{
    for (u32 i = 0; i < CONSOLE_COUNT; i++) {
        if (consoles[i].down) {
            if (consoleID != NULL)
                *consoleID = i;
            return true;
        }
    }
    return false;
}

void setConsole(s32 consoleID, u8 down, u8 x, u8 y)
{
    consoles[consoleID].changed = down ^ consoles[consoleID].down;
    consoles[consoleID].down = down;
    consoles[consoleID].x = x;
    consoles[consoleID].y = y;
}

void setConsole(s32 consoleID, TPData data)
{
    consoles[consoleID].changed = data.touch ^ consoles[consoleID].down;
    consoles[consoleID].down = data.touch;
    consoles[consoleID].x = data.x;
    consoles[consoleID].y = data.y;
}

void update()
{
    if (SoftReset::requested) {
        for (s32 i = 0; i < CONSOLE_COUNT; i++)
            setConsole(i, false, 0, 0);
        return;
    }
    for (s32 i = 0; i < CONSOLE_COUNT; i++) {
        const Source* source = sources[i];
        if (source == NULL)
            setConsole(i, Net::getConsoleTouchPad(i));
        else
            setConsole(i, source->data);
    }
    localConsoleID = Net::localAid;
}

void initialize()
{
    Input::initTouchPad();
    for (s32 i = 0; i < CONSOLE_COUNT; i++)
        sources[i] = NULL;
}

s32 findArea(const Area* areas, u32 x, u32 y)
{
    for (; areas->id != -1; areas++) {
        if (x >= areas->left && x < areas->right && y >= areas->top && y < areas->bottom)
            return areas->id;
    }
    return -1;
}

void updatePlayers()
{
    for (s32 i = 0; i < PLAYER_COUNT; i++) {
        const State& state = consoles[i];
        playerChanged[i] = state.down ^ playerDown[i];
        playerDown[i] = state.down;
        playerX[i] = state.x;
        playerY[i] = state.y;
    }
}

void resetPlayers()
{
    for (s32 i = 0; i < PLAYER_COUNT; i++) {
        playerDown[i] = 0;
        playerChanged[i] = 0;
        playerX[i] = 0;
        playerY[i] = 0;
    }
}

}

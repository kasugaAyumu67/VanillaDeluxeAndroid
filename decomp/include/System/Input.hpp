#pragma once

#include "Nitro/Pad.hpp"

// The buttons of all consoles ("console...", by the console's number) and what they mean for the players
// ("player...", with the layout chosen in the options). Keys are the bits PAD_...
namespace Input {

struct KeyState {
    u16 held;
    u16 pressed;                    // this frame
};

// The keys for each action.
struct Mapping {
    u16 unk0;
    u16 jumpKeys;
    u16 selectKey;
    u16 startKey;
    u16 rightKey;
    u16 leftKey;
    u16 upKey;
    u16 downKey;
    u16 rKey;
    u16 lKey;
    u16 unk14;
    u16 runKeys;
};
CHECK_SIZEOF(Mapping, 0x18);

#define INPUT_REPEAT_DELAY 16       // frames until a held key counts as pressed again
#define INPUT_REPEAT_RATE 8         // and between the times after that
#define INPUT_STACK_SIZE 4          // frames that are remembered

extern const u16 unusedDirectionalFlags[16];
extern bool softResetHeld;          // L, R, Start and Select
extern u8 localConsoleID;
extern u16 consoleKeysTimer[4];
extern u16 consoleKeysUp[4];        // let go this frame
extern u16 consoleKeysRepeated[4];
extern KeyState consoleKeys[4];

extern u16 playerKeysHeld[2];
extern u16 playerKeysPressed[2];
extern u16 playerKeysRepeated[2];
extern u16 playerDirectionalFlags[2];
extern u16 playerRepeatRate[2];
extern u16 playerRepeatDelay[2];
extern u16 playerRepeatTimer[2];
extern s32 playerKeyStackID;
extern u16 playerKeysPressedStack[2][INPUT_STACK_SIZE];
extern u16 playerKeysHeldStack[2][INPUT_STACK_SIZE];
extern Mapping playerMapping[2];

// Recorded play: a byte for each frame, with the directions in the upper half, 1 for running and 2 for jumping.
extern s32 virtualPlayerInputEnabled;
extern const u8* virtualPlayerInputPatternSource;
extern u32 virtualPlayerInputLength;
extern s32 virtualPlayerInputTimer;

void update();                      // every frame
void updateConsoleInput(u32 consoleAID, u16 keys);
bool getFirstConsoleKeysHeld(u32* consoleID, u16 keys);
bool getFirstConsoleKeysPressed(u32* consoleID, u16 keys);
void updateHorizontalSelectionIterator(s32* iterator, s32 max);     // a menu's selection, by the first console's keys
void updateVerticalSelectionIterator(s32* iterator, s32 max);

void initPlayerMapping();
void setPlayerMapping(u32 controls, u32 playerID);      // OptionSave::Controls
bool updatePlayerInput();           // true: the recorded play is over
u16 updateVirtualPlayerInput(u32 playerID);

// The console's own keys and touch screen.
u16 readKeys();
void initTouchPad();
void readTouchPad(TPData* point);

inline u16 getHeldKeys(u8 console)
{
    return consoleKeys[console].held;
}

inline u16 getPressedKeys(u8 console)
{
    return consoleKeys[console].pressed;
}

inline u16 getRepeatedKeys(u8 console)
{
    return consoleKeysRepeated[console];
}

inline u16 getUpKeys(u8 console)
{
    return consoleKeysUp[console];
}

inline u16 getPlayerHeldKeys(u8 player)
{
    return playerKeysHeld[player];
}

inline u16 getPlayerPressedKeys(u8 player)
{
    return playerKeysPressed[player];
}

inline u16 getPlayerRepeatedKeys(u8 player)
{
    return playerKeysRepeated[player];
}

}

#include "System/Input.hpp"
#include "System/SoftReset.hpp"
#include "Game/Game.hpp"
#include "Net/Net.hpp"

const u16 Input::unusedDirectionalFlags[16] = {
    0x0, 0x4000, 0xc000, 0x4000, 0x8000, 0x6000, 0xa000, 0x6000, 0x0, 0x2000, 0xe000, 0x2000, 0x8000, 0x6000,
    0xa000, 0x6000
};

bool Input::softResetHeld;
u8 Input::localConsoleID;
u16 Input::consoleKeysTimer[4];
u16 Input::consoleKeysUp[4];
u16 Input::consoleKeysRepeated[4];
Input::KeyState Input::consoleKeys[4];
u16 Input::playerKeysHeld[2];
u16 Input::playerKeysPressed[2];
s32 Input::virtualPlayerInputTimer;
const u8* Input::virtualPlayerInputPatternSource;
s32 Input::virtualPlayerInputEnabled;
s32 Input::playerKeyStackID;
u32 Input::virtualPlayerInputLength;
u16 Input::playerDirectionalFlags[2];
u16 Input::playerRepeatRate[2];
u16 Input::playerRepeatDelay[2];
u16 Input::playerRepeatTimer[2];
u16 Input::playerKeysRepeated[2];
u16 Input::playerKeysPressedStack[2][4];
u16 Input::playerKeysHeldStack[2][4];
Input::Mapping Input::playerMapping[2];


#define SOFT_RESET_KEYS (PAD_BUTTON_L | PAD_BUTTON_R | PAD_BUTTON_START | PAD_BUTTON_SELECT)
#define VIRTUAL_RUN 1
#define VIRTUAL_JUMP 2
#define VIRTUAL_DIRECTIONS 0xF0
#define VIRTUAL_INPUT_MAX_LENGTH 0xFC0

namespace Input {

void updateHorizontalSelectionIterator(s32* iterator, s32 max)
{
    u16 keys = getRepeatedKeys(0);
    if (keys & PAD_KEY_RIGHT) {
        ++*iterator;
        if (*iterator >= max)
            *iterator = 0;
    } else if (keys & PAD_KEY_LEFT) {
        --*iterator;
        if (*iterator < 0)
            *iterator = max - 1;
    }
}

void updateVerticalSelectionIterator(s32* iterator, s32 max)
{
    u16 keys = getRepeatedKeys(0);
    if (keys & PAD_KEY_DOWN) {
        ++*iterator;
        if (*iterator >= max)
            *iterator = 0;
    } else if (keys & PAD_KEY_UP) {
        --*iterator;
        if (*iterator < 0)
            *iterator = max - 1;
    }
}

bool getFirstConsoleKeysHeld(u32* consoleID, u16 keys)
{
    for (u32 i = 0; i < 4; i++) {
        if (consoleKeys[i].held & keys) {
            if (consoleID != NULL)
                *consoleID = i;
            return true;
        }
    }
    return false;
}

bool getFirstConsoleKeysPressed(u32* consoleID, u16 keys)
{
    for (u32 i = 0; i < 4; i++) {
        if (consoleKeys[i].pressed & keys) {
            if (consoleID != NULL)
                *consoleID = i;
            return true;
        }
    }
    return false;
}

void updateConsoleInput(u32 consoleAID, u16 keys)
{
    if ((keys & (PAD_KEY_LEFT | PAD_KEY_RIGHT)) == (PAD_KEY_LEFT | PAD_KEY_RIGHT))
        keys &= ~(PAD_KEY_LEFT | PAD_KEY_RIGHT);
    if ((keys & (PAD_KEY_UP | PAD_KEY_DOWN)) == (PAD_KEY_UP | PAD_KEY_DOWN))
        keys &= ~(PAD_KEY_UP | PAD_KEY_DOWN);
    if ((keys & SOFT_RESET_KEYS) == SOFT_RESET_KEYS && consoleAID == localConsoleID)
        softResetHeld = true;
    u16 before = consoleKeys[consoleAID].held;
    u16 changed = keys ^ before;
    consoleKeys[consoleAID].held = keys;
    consoleKeys[consoleAID].pressed = keys & changed;
    consoleKeysUp[consoleAID] = before & changed;
}

// Keys that are held count as pressed again and again. All keys of a console share the timer, which every held one moves.
static inline void updateRepeatedKeys(u16 held, u16 pressed, u16* repeated, u16* timer, u16 delay, u16 rate)
{
    *repeated = 0;
    for (u32 i = 0; i < 16; i++) {
        u32 key = 1 << i;
        if (pressed & key) {
            *repeated |= key;
            *timer = delay;
        } else if (held & key) {
            if (*timer != 0) {
                --*timer;
            } else {
                *repeated |= key;
                *timer = rate;
            }
        }
    }
}

void update()
{
    softResetHeld = false;
    if (SoftReset::requested) {
        for (u32 i = 0; i < 4; i++)
            updateConsoleInput(i, 0);
        return;
    }
    localConsoleID = Net::localAid;
    for (u32 i = 0; i < 4; i++)
        updateConsoleInput(i, Net::getConsoleKeys(i));
    for (u32 i = 0; i < 4; i++) {
        updateRepeatedKeys(consoleKeys[i].held, consoleKeys[i].pressed, &consoleKeysRepeated[i], &consoleKeysTimer[i],
                           INPUT_REPEAT_DELAY, INPUT_REPEAT_RATE);
    }
}

u16 updateVirtualPlayerInput(u32 playerID)
{
    if (playerID != 0 || virtualPlayerInputLength == 0)
        return 0;
    u8 pattern = *virtualPlayerInputPatternSource;
    virtualPlayerInputTimer++;
    virtualPlayerInputPatternSource++;
    virtualPlayerInputLength--;
    u16 keys = pattern & VIRTUAL_DIRECTIONS;
    if (pattern & VIRTUAL_RUN)
        keys |= playerMapping[0].runKeys;
    if (pattern & VIRTUAL_JUMP)
        keys |= playerMapping[0].jumpKeys;
    return keys;
}

void setPlayerMapping(u32 controls, u32 playerID)
{
    Mapping& mapping = playerMapping[playerID];
    mapping.unk0 = 0;
    mapping.unk14 = 0;
    if (controls != 0) {
        mapping.jumpKeys = PAD_BUTTON_A | PAD_BUTTON_B;
        mapping.runKeys = PAD_BUTTON_X | PAD_BUTTON_Y;
    } else {
        mapping.jumpKeys = PAD_BUTTON_A | PAD_BUTTON_X;
        mapping.runKeys = PAD_BUTTON_B | PAD_BUTTON_Y;
    }
}

bool updatePlayerInput()
{
    for (u32 i = 0; i < 2; i++) {
        u16 keys = virtualPlayerInputEnabled == true ? updateVirtualPlayerInput(i) : consoleKeys[i].held;
        u16 pressed = keys & (keys ^ playerKeysHeld[i]);
        playerKeysHeld[i] = keys;
        playerKeysPressed[i] = pressed;
        playerDirectionalFlags[i] = unusedDirectionalFlags[(keys & PAD_PLUS_KEY_MASK) >> 4];
        updateRepeatedKeys(keys, pressed, &playerKeysRepeated[i], &playerRepeatTimer[i], playerRepeatDelay[i],
                           playerRepeatRate[i]);
        playerKeysHeldStack[i][playerKeyStackID] = playerKeysHeld[i];
        playerKeysPressedStack[i][playerKeyStackID] = pressed;
    }
    playerKeyStackID++;
    if (playerKeyStackID >= INPUT_STACK_SIZE)
        playerKeyStackID = 0;
    return virtualPlayerInputEnabled && virtualPlayerInputTimer >= VIRTUAL_INPUT_MAX_LENGTH;
}

void initPlayerMapping()
{
    playerKeyStackID = 0;
    for (u32 i = 0; i < 2; i++) {
        playerRepeatRate[i] = INPUT_REPEAT_RATE;
        playerKeysHeld[i] = 0;
        playerDirectionalFlags[i] = 0;
        playerKeysPressed[i] = 0;
        playerKeysRepeated[i] = 0;
        playerRepeatTimer[i] = 0;
        playerRepeatDelay[i] = INPUT_REPEAT_DELAY;
        for (u32 k = 0; k < INPUT_STACK_SIZE; k++) {
            playerKeysHeldStack[i][k] = 0;
            playerKeysPressedStack[i][k] = 0;
        }
    }
    for (u32 i = 0; i < 2; i++) {
        Mapping& mapping = playerMapping[i];
        mapping.selectKey = PAD_BUTTON_SELECT;
        mapping.startKey = PAD_BUTTON_START;
        mapping.rightKey = PAD_KEY_RIGHT;
        mapping.leftKey = PAD_KEY_LEFT;
        mapping.upKey = PAD_KEY_UP;
        mapping.downKey = PAD_KEY_DOWN;
        mapping.rKey = PAD_BUTTON_R;
        mapping.lKey = PAD_BUTTON_L;
        mapping.unk14 = 0x400;
        setPlayerMapping(Game::controls[i], i);
    }
}

}

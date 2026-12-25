// ov011
#include "Game/Game.hpp"
#include "Player/PlayerBase.hpp"
#include "System/Input.hpp"

#define HORIZONTAL_KEYS (PAD_KEY_RIGHT | PAD_KEY_LEFT)

bool PlayerBase::getBufferedJumpPressed() const
{
    for (s32 i = 0; i < 4; i++) {
        if (Game::playerJumpPressedRingBuffer[linkedPlayerID][i] != 0)
            return true;
    }
    return false;
}

u16 PlayerBase::getKeysPressed() const
{
    const Input::Mapping& mapping = Input::playerMapping[linkedPlayerID];
    return keysPressed & (mapping.runKeys | mapping.jumpKeys | PAD_PLUS_KEY_MASK);
}

u16 PlayerBase::getGroundPoundCancelKeyHeldEx() const
{
    return keysHeld & HORIZONTAL_KEYS ? 0 : getUpKeyHeld();
}

u16 PlayerBase::leftKeyHeld() const
{
    return getLeftKeyHeld();
}

u16 PlayerBase::rightKeyHeld() const
{
    return getRightKeyHeld();
}

u16 PlayerBase::upKeyHeld() const
{
    return getUpKeyHeld();
}

u16 PlayerBase::downKeyHeld() const
{
    return getDownKeyHeld();
}

u16 PlayerBase::getCrouchKeyHeldEx() const
{
    return getDirectionalKeysHeld() & (PAD_PLUS_KEY_MASK & ~PAD_KEY_DOWN) ? 0 : getDownKeyHeld();
}

u16 PlayerBase::getCrouchKeyPressedEx() const
{
    return getDirectionalKeysHeld() & (PAD_PLUS_KEY_MASK & ~PAD_KEY_DOWN) ? 0 : getDownKeyPressed();
}

u16 PlayerBase::getCrouchKeyHeld() const
{
    return getDownKeyHeld();
}

u16 PlayerBase::getHorizontalKeysHeld() const
{
    return (keysHeld & HORIZONTAL_KEYS) >> 4;
}

u16 PlayerBase::getJumpKeyHeld() const
{
    return getJumpKeysHeld();
}

u16 PlayerBase::getJumpKeyPressed() const
{
    return getJumpKeysPressed();
}

u16 PlayerBase::getFireKeyPressed() const
{
    switch (Game::holdKeyMode) {
    case Game::HOLD_ALL_BY_R:
        return getRKeyPressed();
    }
    return getRunKeysPressed();
}

u16 PlayerBase::getCarryKeysPressed() const
{
    switch (Game::holdKeyMode) {
    case Game::HOLD_ALL_BY_R:
        return getRKeyPressed();
    }
    return getRunKeysPressed();
}

u16 PlayerBase::getCarryKeysHeld() const
{
    switch (Game::holdKeyMode) {
    case Game::HOLD_ALL_BY_R:
        return getRKeyHeld();
    }
    return getRunKeysHeld();
}

u16 PlayerBase::getActionKeysPressed() const
{
    switch (Game::holdKeyMode) {
    case Game::HOLD_PLAYER_BY_R:
    case Game::HOLD_ALL_BY_R:
        return getRKeyPressed();
    }
    return getRunKeysPressed();
}

u16 PlayerBase::getActionKeysHeld() const
{
    switch (Game::holdKeyMode) {
    case Game::HOLD_PLAYER_BY_R:
    case Game::HOLD_ALL_BY_R:
        return getRKeyHeld();
    }
    return getRunKeysHeld();
}

u16 PlayerBase::getRunKeyPressed() const
{
    return getRunKeysPressed();
}

u16 PlayerBase::getRunKeyHeld() const
{
    return getRunKeysHeld();
}

u16 PlayerBase::getDownKeyHeldEx() const
{
    return keysHeld & (PAD_PLUS_KEY_MASK & ~PAD_KEY_DOWN) ? 0 : keysHeld & PAD_KEY_DOWN;
}

u16 PlayerBase::getUpKeyHeldEx() const
{
    return keysHeld & (PAD_PLUS_KEY_MASK & ~PAD_KEY_UP) ? 0 : keysHeld & PAD_KEY_UP;
}

u16 PlayerBase::getRunKeysHeld() const
{
    return keysHeld & Input::playerMapping[linkedPlayerID].runKeys;
}

u16 PlayerBase::getRunKeysPressed() const
{
    return keysPressed & Input::playerMapping[linkedPlayerID].runKeys;
}

u16 PlayerBase::getJumpKeysHeld() const
{
    return keysHeld & Input::playerMapping[linkedPlayerID].jumpKeys;
}

u16 PlayerBase::getJumpKeysPressed() const
{
    return keysPressed & Input::playerMapping[linkedPlayerID].jumpKeys;
}

u16 PlayerBase::getRKeyHeld() const
{
    return keysHeld & Input::playerMapping[linkedPlayerID].rKey;
}

u16 PlayerBase::getRKeyPressed() const
{
    return keysPressed & Input::playerMapping[linkedPlayerID].rKey;
}

u16 PlayerBase::getDownKeyPressed() const
{
    return keysPressed & PAD_KEY_DOWN;
}

u16 PlayerBase::getRightKeyHeld() const
{
    return keysHeld & PAD_KEY_RIGHT;
}

u16 PlayerBase::getLeftKeyHeld() const
{
    return keysHeld & PAD_KEY_LEFT;
}

u16 PlayerBase::getDownKeyHeld() const
{
    return keysHeld & PAD_KEY_DOWN;
}

u16 PlayerBase::getUpKeyHeld() const
{
    return keysHeld & PAD_KEY_UP;
}

u16 PlayerBase::getDirectionalKeysPressed() const
{
    return keysPressed & PAD_PLUS_KEY_MASK;
}

u16 PlayerBase::getDirectionalKeysHeld() const
{
    return keysHeld & PAD_PLUS_KEY_MASK;
}

void PlayerBase::releaseHorizontalKeys()
{
    keysHeld &= ~HORIZONTAL_KEYS;
    keysPressed &= ~HORIZONTAL_KEYS;
}

void PlayerBase::releaseKeys()
{
    keysHeld = 0;
    keysPressed = 0;
}

void PlayerBase::fetchKeys()
{
    keysHeld = Input::playerKeysHeld[linkedPlayerID];
    keysPressed = Input::playerKeysPressed[linkedPlayerID];
}

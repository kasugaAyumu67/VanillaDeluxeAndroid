// ov010
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageFX.hpp"
#include "Graphics/FadeMask.hpp"
#include "Graphics/Fader.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"

// Transitions at the end of a match of Mario vs. Luigi, and of a player that waits while the other one is at the
// flagpole.

// The one that lost only stands still.
bool Player::versusDummyTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        beginTransition();
        break;
    case STEP_END:
        break;
    }
    return true;
}

bool Player::versusCompleteTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN: {
        transitionStateStep++;
        beginTransition();
        Stage::requests |= Stage::REQUEST_LOCK_PLAYER_0 << linkedPlayerID;
        transitionTimer = 300;
        stopBGM(0);
        u32 settings;
        if ((u32)linkedPlayerID == Game::localPlayerID)
            settings = StageFX::getSettings(StageFX::VS_CLEAR, characterID, 0);
        else
            settings = StageFX::getSettings(StageFX::VS_LOSE, characterID ^ 1, 0);
        Actor::spawnActor(OBJECT_STAGE_FX, settings, NULL, NULL, NULL, NULL);
        break;
    }
    case STEP_END:
        break;
    }
    return true;
}

bool Player::versusTimesUpTransitState(void* arg)
{
    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        beginTransition();
        Stage::requests |= Stage::REQUEST_LOCK_PLAYER_0 << linkedPlayerID;
        transitionTimer = 500;
        if ((u32)linkedPlayerID == Game::localPlayerID) {
            playSFXUnique(SFX_PLAYER_DOWN, &position);
            stopBGM(0);
            Actor::spawnActor(OBJECT_STAGE_FX, StageFX::getSettings(StageFX::VS_TIMES_UP, characterID, 0),
                              NULL, NULL, NULL, NULL);
        }
        break;
    case STEP_END:
        break;
    default:
        if (Math::tick(transitionTimer) == 0)
            Stage::exitLevel(Stage::EXIT_NONE);
        break;
    }
    return true;
}

bool Player::flagpoleWaitTransitState(void* arg)
{
    enum { WAITS_FOR_FADE = 1, FADES };

    switch (transitionStateStep) {
    case STEP_BEGIN:
        transitionStateStep++;
        beginTransition();
        break;
    case STEP_END:
        break;
    case WAITS_FOR_FADE:
        if (Game::fader.fadingState[linkedPlayerID] & (Fader::FADING_OUT | Fader::FADED_OUT))
            transitionStateStep++;
        break;
    case FADES: {
        s32 playerID = linkedPlayerID;
        if (!(Game::fader.fadingState[playerID] & Fader::FADING_OUT)) {
            transitionStateStep++;
            Game::fader.fadeMaskShape[playerID] = FadeMask::getCharacterFadeMaskID(Game::getPlayerCharacter(playerID));
            Game::fader.fadingState[playerID] |= Fader::FADING_IN | Fader::START_IN;
        }
        break;
    }
    }
    return true;
}

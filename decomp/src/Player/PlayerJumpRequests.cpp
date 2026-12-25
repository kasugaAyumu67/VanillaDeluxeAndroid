// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Player/PlayerSounds.hpp"

// Jumps and whirls that the player's own states and others ask for.

#define LEDGE_JUMP_VELOCITY FX32(3.001953125)
#define SPIN_BLOCK_JUMP_VELOCITY FX32(6)
#define SPIN_BLOCK_SPIN_FORCE 0x1200
#define SPIN_FORCE 0x1000

void Player::releaseHorizontalKeys()
{
    riddenCloudGUID = 0;
    physicsFlag &= ~PHYSICS_IGNORE_HORIZONTAL_KEYS;
}

bool Player::doTornadoWhirl()
{
    tryReleaseHeldActor();
    releaseHorizontalKeys();
    switchMainState(&Player::tornadoWhirlState, NULL);
    return true;
}

bool Player::doBounceWhirl()
{
    tryReleaseHeldActor();
    releaseHorizontalKeys();
    switchMainState(&Player::bounceWhirlState, NULL);
    return true;
}

// Off a block that spins, while it turns the player.
bool Player::trySpinBlockJump()
{
    SpinJumpState jump;
    if (subActionFlag & SUB_ACTION_SPIN_BLOCK && spinBlockAngle != 0) {
        jump.force = SPIN_BLOCK_JUMP_VELOCITY;
        jump.spinForce = SPIN_BLOCK_SPIN_FORCE;
        jump.triggerSFX = true;
        if (trySpinJump(jump)) {
            playSFXUnique(spinJumpSFXs[characterID], &position);
            return true;
        }
    }
    return false;
}

bool Player::trySpinJump(const SpinJumpState& jump)
{
    tryReleaseHeldActor();
    if (mainState == &Player::spinJumpState)
        beginSpinJump(&jump);
    else
        switchMainState(&Player::spinJumpState, (void*)&jump);
    return true;
}

bool Player::doSpinJump(fx32 force)
{
    return trySpinJump(SpinJumpState(force, SPIN_FORCE, true));
}

bool Player::tryJump(fx32 force, u16 duration, bool playSFX, bool noConsecutive, s8 variation)
{
    JumpState jump;
    if (mainState == &Player::ledgeState)
        jumpFromLedge = true;
    if (jumpFromLedge) {
        variation = 6;                      // the wall jump's
        force = LEDGE_JUMP_VELOCITY;
    }
    if (Game::getPlayerDead(linkedPlayerID))
        return false;

    consecutiveJumpTimer = 0;
    if (mainState == &Player::jumpState) {
        subActionFlag &= ~SUB_ACTION_NO_GROUND_POUND;
        if (force != 0) {
            jump.force = force;
            jump.triggerSFX = playSFX;
            jump.noConsecutive = noConsecutive;
            jump.allowZeroForce = false;
            jump.variation = variation;
            restartJump(&jump);
        } else {
            restartJump(NULL);
        }
    } else if (mainState == &Player::fireState) {
        velocity.y = force;
        if (playSFX)
            playJumpSFX();
    } else if (mainState == &Player::spinJumpState) {
        trySpinJump(SpinJumpState(force, spinJumpSpinForce, playSFX));
    } else {
        subActionFlag &= ~SUB_ACTION_NO_GROUND_POUND;
        jump.force = force;
        jump.triggerSFX = playSFX;
        jump.noConsecutive = noConsecutive;
        jump.allowZeroForce = false;
        jump.variation = variation;
        switchMainState(&Player::jumpState, &jump);
    }
    actionFlag &= ~ACTION_BOUNCY_BRICKS_JUMP;
    physicsFlag &= ~PHYSICS_WATER_TALL_JUMP;
    collisionFlag &= ~TOUCHES_GROUND;
    jumpDuration = duration;
    return true;
}

bool Player::jumpOffPlayer(fx32 force, u16 duration, bool playSFX, bool noConsecutive, s8 variation)
{
    if (!isFree())
        return false;
    if (actionFlag & ACTION_IN_SHELL) {
        collisionFlag &= ~TOUCHES_GROUND;
        jumpDuration = duration;
        velocity.y = force;
        if (mainState != &Player::shellState)
            switchMainState(&Player::shellState, NULL);
        return true;
    }
    return tryJump(force, duration, playSFX, noConsecutive, variation);
}

bool Player::doJump(fx32 force, u16 duration, bool playSFX, bool noConsecutive, s8 variation)
{
    if (!isFree())
        return false;
    return tryJump(force, duration, playSFX, noConsecutive, variation);
}

bool Player::doJumpEx(fx32 force, u16 duration, u8 lockHorizontalDuration, bool playSFX, bool noConsecutive, s8 variation)
{
    if (!doJump(force, duration, playSFX, noConsecutive, variation))
        return false;
    jumpLockHorizontalTimer = lockHorizontalDuration;
    return true;
}

bool Player::grabPendulum()
{
    switchMainState(&Player::pendulumState, NULL);
    return true;
}

// ov010
#include "Player/Player.hpp"
#include "Game/Fireball.hpp"
#include "Game/Game.hpp"
#include "Game/StageItems.hpp"
#include "Player/PlayerSounds.hpp"

// What the player does next: by the keys, and by what it stands on or touches. These are tried in turn, until one of
// them goes on to another state.

#define FIREBALLS_MAX 2                 // of each player
#define PUSH_FRAMES 60                  // so long it only walks against it
#define SLIDE_MIN_FRAMES 9

const u32 Player::wallJumpCollisionFlags[2] = { TOUCHES_FULL_WALL_RIGHT, TOUCHES_FULL_WALL_LEFT };

bool Player::trySlideOnStairs()
{
    if (isAtLeftEnd())
        return false;
    if (!(collisionFlag & TOUCHES_WATER) && collisionFlag & TOUCHES_COLLAPSED_STAIRS) {
        switchMainState(&Player::slideState, NULL);
        return true;
    }
    return false;
}

bool Player::tryGroundStates()
{
    if (collisionFlag & TOUCHES_LEDGE) {
        switchMainState(&Player::ledgeState, NULL);
        return true;
    }
    if (trySlideOnStairs())
        return true;
    if (mainState == &Player::fireState)
        return false;

    if (mainState != &Player::crouchState) {
        if (tryJumpState())
            return true;
        if (mainState != &Player::jumpState && !(collisionFlag & TOUCHES_GROUND)) {
            velocity.y = 0;
            if (groundRemovedTimer == 0) {
                if (collisionFlag & TOUCHES_WATER)
                    switchMainState(&Player::swimState, NULL);
                else
                    switchMainState(&Player::jumpState, NULL);
                return true;
            }
        }
    }

    if (mainState != &Player::turnState) {
        bool locked = unusedIdleLock == 1 && mainState == &Player::idleState;
        if (!locked && getHorizontalKeysHeld() && direction != lastDirection) {
            switchMainState(&Player::turnState, NULL);
            return true;
        }
        if (tryCrouchState(false))
            return true;
    }
    return false;
}

bool Player::tryCrouchState(bool crouched)
{
    if (mainState == &Player::crouchState)
        return false;

    if (!(collisionFlag & TOUCHES_WATER) && collisionMgr.canSlide()) {
        if (mainState != &Player::idleState)
            return false;
        if (getCrouchKeyHeld()) {
            switch (currentPowerup) {
            case POWERUP_MEGA:
                if (isAtLeftEnd())
                    break;
                switchMainState(&Player::slideState, NULL);
                return true;

            case POWERUP_SHELL:
                tryReleaseHeldActor();
                switchMainState(&Player::shellState, NULL);
                return true;

            default:
                if (isAtLeftEnd())
                    switchMainState(&Player::crouchState, (void*)crouched);
                else
                    switchMainState(&Player::slideState, NULL);
                return true;
            }
        }

        // The steepest slopes make it slide without the key, unless it is fast.
        if (collisionMgr.getGroundSteepness() != CollisionMgr::STEEPNESS_1X2 || MATH_ABS(velH) >= FX32(1.5))
            return false;
        switch (currentPowerup) {
        case POWERUP_MEGA:
            if (isAtLeftEnd())
                return false;
            switchMainState(&Player::slideState, NULL);
            slideTimer = SLIDE_MIN_FRAMES;
            return true;

        case POWERUP_SHELL:
            tryReleaseHeldActor();
            switchMainState(&Player::shellState, NULL);
            slideTimer = SLIDE_MIN_FRAMES;
            return true;

        default:
            if (isAtLeftEnd()) {
                switchMainState(&Player::crouchState, (void*)crouched);
            } else {
                switchMainState(&Player::slideState, NULL);
                slideTimer = SLIDE_MIN_FRAMES;
            }
            return true;
        }
    }

    if (collisionFlag & (TOUCHES_TIGHTROPE | TOUCHES_QUICKSAND | TOUCHES_QUICKSAND_TOP))
        return false;
    if (pipeLockTimer != 0 && collisionMgr.accessPipeUp(NULL))
        return false;                           // the key was for the pipe
    if (subActionFlag & SUB_ACTION_ON_PIPE_CANNON || !getCrouchKeyHeld())
        return false;
    switch (currentPowerup) {
    case POWERUP_MEGA:
        return false;

    case POWERUP_MINI:
        if (collisionFlag & TOUCHES_LIQUID)
            physicsFlag &= ~PHYSICS_WALKING_ON_WATER;
        return false;

    case POWERUP_SHELL:
        tryReleaseHeldActor();
        playSFXUnique(SFX_CROUCH_IN_SHELL, &position);
        switchMainState(&Player::shellState, NULL);
        return true;

    default:
        if (isHoldingActor())
            return false;
        switchMainState(&Player::crouchState, (void*)crouched);
        return true;
    }
}

bool Player::tryJumpState()
{
    u32 noStroke = false;
    if (!(collisionFlag & TOUCHES_GROUND) || collisionFlag & TOUCHES_LEDGE)
        return false;
    if (collisionFlag & TOUCHES_WATER) {
        if (!getJumpKeyPressed())
            return false;
        switchMainState(&Player::swimState, &noStroke);
        return true;
    }
    return tryKeyJump();
}

bool Player::tryFireState()
{
    if (currentPowerup != POWERUP_FIRE || isHoldingActor() || Fireballs::activeFireballs[linkedPlayerID] >= FIREBALLS_MAX)
        return false;
    if (mainState != &Player::idleState && mainState != &Player::swimState
        && (mainState != &Player::jumpState || consecutiveJumps == 2)) {
        return false;
    }
    if (!getFireKeyPressed())
        return false;
    switchMainState(&Player::fireState, NULL);
    return true;
}

bool Player::trySwimState()
{
    if (Game::getPlayerDead(linkedPlayerID))
        return false;
    if (collisionFlag & TOUCHES_WATER && !(collisionFlag & TOUCHES_GROUND) && !(physicsFlag & PHYSICS_NO_SWIM_START)) {
        if (getJumpKeyPressed()) {
            u32 noStroke = false;
            switchMainState(&Player::swimState, &noStroke);
        } else {
            switchMainState(&Player::swimState, NULL);
        }
        return true;
    }
    return false;
}

bool Player::tryClimbStates()
{
    if (isMega())
        return false;
    if (actionFlag & ACTION_CLIMBING) {
        if (mainState != &Player::fenceTurnState && tryKeyJump())
            rotation.y = getDirectionalRotation(direction);
        return true;
    }
    if (!isHoldingActor() && physicsFlag & PHYSICS_NOT_SHOOTING && velocity.y <= 0 && getUpKeyHeld()
        && collisionFlag & (TOUCHES_CLIMBABLE_TOP_LEFT | TOUCHES_CLIMBABLE_TOP_RIGHT)
        && (collisionMgr.climbableType != CollisionMgr::CLIMBABLE_VINE
            || environmentFlag & (ENVIRONMENT_CLIMBABLE_BOTTOM | ENVIRONMENT_CLIMBABLE_TOP))) {
        switchMainState(&Player::climbState, NULL);
        return true;
    }

    if (mainState == &Player::poleState)
        return true;
    if (poleGrabTimer == 0 && !isHoldingActor() && collisionFlag & TOUCHES_POLE && velocity.y <= 0) {
        switchMainState(&Player::poleState, NULL);
        return true;
    }
    return false;
}

bool Player::tryWallStates()
{
    if (collisionFlag & TOUCHES_GROUND) {
        actionFlag &= ~ACTION_WALL_SLIDE;
        return false;
    }
    if (higherJumpFlag == 1 || wallSlideLockTimer != 0 || isMega()
        || actionFlag & (ACTION_UNUSED_KEEP_DIRECTION_2 | ACTION_CLIMBING | ACTION_WALL_SLIDE)
        || physicsFlag & (PHYSICS_WATER_OUT | PHYSICS_LOW_HITBOX) || isHoldingActor()
        || collisionFlag & (TOUCHES_GROUND_SOON | TOUCHES_WATER)) {
        return false;
    }

    u16 keys = getHorizontalKeysHeld();
    if (keys != 0 && collisionFlag & wallJumpCollisionFlags[direction] && horizontalKeysDirection[keys] == direction) {
        if (velocity.y < 0) {
            switchMainState(&Player::wallSlideState, NULL);
            return true;
        }
        if (!(lastCollisionFlag & TOUCHES_GROUND) && getJumpKeyPressed()) {
            switchMainState(&Player::wallJumpState, NULL);
            return true;
        }
    }
    // A little later it can still jump off the wall.
    if (!(lastCollisionFlag & TOUCHES_GROUND) && getJumpKeyPressed()) {
        if (wallSlideLeftTimer != 0) {
            direction = LEFT;
            switchMainState(&Player::wallJumpState, NULL);
            return true;
        }
        if (wallSlideRightTimer != 0) {
            direction = RIGHT;
            switchMainState(&Player::wallJumpState, NULL);
            return true;
        }
    }
    return false;
}

bool Player::tryPushState()
{
    if (!isMega() && constrainedMovement != CONSTRAINED_CARRIED && collisionFlag & TOUCHES_GROUND
        && !(collisionFlag & TOUCHES_WATER) && !isHoldingActor() && !(physicsFlag & PHYSICS_HANG_LEDGE)
        && mainState != &Player::crouchState && isPushingWall()) {
        pushTimer++;
        if (pushTimer < PUSH_FRAMES)
            return false;
        pushTimer = PUSH_FRAMES;
        switchMainState(&Player::pushState, NULL);
        return true;
    }
    pushTimer = 0;
    return false;
}

bool Player::isPushingWall() const
{
    u8 side = direction;
    if (!(horizontalKeysMask[side] & getDirectionalKeysHeld()))
        return false;
    return side == RIGHT ? actionFlag & ACTION_PUSHED_LEFT : actionFlag & ACTION_PUSHED_RIGHT;
}

bool Player::tryKeyJump()
{
    if (!getJumpKeyPressed() || collisionFlag & TOUCHES_CEILING)
        return false;
    if (!trySpinBlockJump()) {
        JumpState jump;
        jump.triggerSFX = true;
        jump.noConsecutive = true;
        jump.allowZeroForce = false;
        jump.variation = 0;
        if (actionFlag & ACTION_IN_SHELL) {
            if (mainState != &Player::shellState)
                switchMainState(&Player::shellState, NULL);
            shellJump();
        } else if (collisionFlag & TOUCHES_TIGHTROPE) {
            jump.force = constants->jumpVelocity;
            switchMainState(&Player::jumpState, &jump);
            jumpDuration = ropeJumpDuration;
        } else {
            jump.force = 0;
            switchMainState(&Player::jumpState, &jump);
        }
    }
    return true;
}

// Spikes, lava and what else is in the tiles; true when it can't do anything because of that, now or from before.
bool Player::applyTileDamage()
{
    if (constrainedMovement == CONSTRAINED_DAMAGED || constrainedMovement == CONSTRAINED_SHOCKED)
        return true;
    if (damageTileFlags == 0)
        return false;
    switch (damageTileType) {
    case DAMAGE_TILE_LAVA:
        return damage(NULL, 0, 0, DAMAGE_LAVA);

    case DAMAGE_TILE_POISON:
        return damage(NULL, 0, 0, DAMAGE_POISON);

    case DAMAGE_TILE_CRUSHED:
        if (isMega()) {
            disableMegaPower();
            return true;
        }
        return damage(NULL, 0, 0, DAMAGE_DEATH);

    default: {
        StageActor* nobody = NULL;
        return dealDamage(*nobody, 0, 0, DAMAGE_HIT);
    }
    }
}

void Player::updateMainLogic()
{
    if (constrainedMovement == CONSTRAINED_DAMAGED || constrainedMovement == CONSTRAINED_SHOCKED)
        return;
    if (applyTileDamage() || subActionFlag & SUB_ACTION_LOCK_HORIZONTAL)
        return;
    if (tryClimbStates() || tryPushState() || tryWallStates() || tryFireState())
        return;
    trySwimState();
}

bool Player::kickShell(fx32 velocity, u32 stomped)
{
    switch (getShellState()) {
    case SHELL_IDLE:
        velH = velocity;
        if (mainState == &Player::shellState)
            targetVelH = velH < 0 ? -PLAYER_SHELL_VELOCITY : PLAYER_SHELL_VELOCITY;
        else
            switchMainState(&Player::shellState, NULL);
        return true;

    case SHELL_SLIDING:
        if (stomped) {
            Stage::dropBattleStars(*this, false, false);
            targetVelH = 0;
            velH >>= 1;
            if (mainState != &Player::shellState)
                switchMainState(&Player::shellState, NULL);
            return true;
        }
        break;

    default:
        break;
    }
    return false;
}

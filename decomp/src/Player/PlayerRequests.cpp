// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/PlayerAnimations.hpp"

// What the other actors ask of the player, and what they want to know.

#define ONE_UP_SPARKLE_FRAMES 30

// Up to three times at once; then the oldest ones start again.
void Player::onOneUpCollected()
{
    if (isMega())
        return;
    s16 least = oneUpSparkleTimer[0];
    s32 oldest = 0;
    for (s32 i = 0; i < 3; i++) {
        if (oneUpSparkleTimer[i] == 0) {
            oneUpSparkleTimer[i] = ONE_UP_SPARKLE_FRAMES;
            return;
        }
        if (oneUpSparkleTimer[i] < least) {
            oldest = i;
            least = oneUpSparkleTimer[i];
        }
    }
    oneUpSparkleTimer[oldest] = ONE_UP_SPARKLE_FRAMES;
}

Vec3 Player::getTopSensorPosition()
{
    return Vec3(position.x, position.y + sensors.top.y, position.z);
}

bool Player::trySwitchPowerupDirect(PowerupState powerup)
{
    if (constrainedMovement == CONSTRAINED_DAMAGED || runtimePowerup == powerup || currentPowerup == POWERUP_MEGA)
        return false;
    runtimePowerup = powerup;
    if (currentPowerup == powerup)
        return false;
    switchPowerupDirect(powerup);
    return true;
}

bool Player::bury()
{
    if (transitioningFlag)
        return false;
    tryReleaseHeldActor();
    switchMainState(&Player::buriedState, NULL);
    return true;
}

// Mini Mario always jumps as if there was little gravity.
void Player::setJumpTables(u8 higherJump)
{
    higherJumpFlag = higherJump;
    jumpCurveAccel = &jumpCurveAccelTables[isMini() ? 1 : higherJumpFlag];
    jumpCurveLimit = &jumpCurveLimitTables[higherJumpFlag];
}

bool Player::paralyze()
{
    if (transitioningFlag || !(collisionFlag & TOUCHES_GROUND))
        return false;
    tryReleaseHeldActor();
    switchMainState(&Player::paralyzedState, NULL);
    return true;
}

bool Player::doLightningShock()
{
    if (isMega() || isStarman() || !isControllable())
        return false;
    Game::setMegaTimer(linkedPlayerID, 0);
    Game::playerStarmanTimer[linkedPlayerID] = 0;
    tryReleaseHeldActor();
    switchMainState(&Player::lightningShockState, NULL);
    return true;
}

void Player::enterPipeDown(const Vec3& pipePosition)
{
    entrancePosition.x = pipePosition.x;
    entrancePosition.y = pipePosition.y - FX32(32);
    entrancePosition.z = pipePosition.z;
    pipeType = PIPE_DOWN;
    switchTransitionState(&Player::enterPipeDownTransitState, NULL);
}

void Player::leaveCannon(const Vec3& cannonPosition)
{
    entrancePosition = cannonPosition;
    spinState.position = cannonPosition;
    switchMainState(&Player::leavePipeCannonState, NULL);
}

void Player::enterCannon(const Vec3& cannonPosition)
{
    entrancePosition = cannonPosition;
    spinState.position = cannonPosition;
    switchMainState(&Player::enterPipeCannonState, NULL);
}

// The player stands on a cannon that comes out of a pipe; true when it wants to go in.
bool Player::getCannonTrigger()
{
    if (!canAccessPipe())
        return false;
    subActionFlag |= SUB_ACTION_ON_PIPE_CANNON;
    return downKeyHeld();
}

bool Player::canAccessPipe() const
{
    if (isMega() || pipeLockTimer != 0 || physicsFlag & PHYSICS_LAKITU_CLOUD || isHoldingActor() || isSwitchingPowerup())
        return false;
    if (mainState != &Player::groundPoundState && actionFlag & ACTION_IN_SHELL)
        return false;
    return mainState != &Player::crouchState;
}

bool Player::getDoorTrigger()
{
    return !isHoldingActor() && !isSwitchingPowerup() && mainState == &Player::idleState && getUpKeyHeld();
}

void Player::setSpinBlock(fx32 positionX, s16 angle)
{
    subActionFlag |= SUB_ACTION_SPIN_BLOCK;
    spinBlockPosX = positionX;
    spinBlockAngle = angle;
}

void Player::doDoorTransition(const Vec3& doorPosition)
{
    entrancePosition = doorPosition;
    switchTransitionState(&Player::enterDoorTransitState, NULL);
}

void Player::doWarpZoneTransition()
{
    u32 blend = false;
    switchMainState(&Player::idleState, &blend);
    switchTransitionState(&Player::warpZoneTransitState, NULL);
}

// The right hand, or between both when it carries something with them.
Vec3 Player::getHandsPosition()
{
    Vec3 left = MTX::getPosition(model.nodeTransforms.leftWrist);
    Vec3 right = MTX::getPosition(model.nodeTransforms.rightWrist);
    if (isHoldingActor()) {
        switch (animID) {
        case ANIM_WALK:
        case ANIM_RUN:
        case ANIM_DASH:
        case ANIM_DASH_2:
        case ANIM_JUMP:
        case ANIM_JUMP_2:
        case ANIM_JUMP_END:
        case ANIM_STOOP:
        case ANIM_CARRY_WAIT:
        case ANIM_CARRY_WALK:
        case ANIM_SWIM_CARRY:
        case ANIM_PADDLE_CARRY:
        case ANIM_SWIM_THROW:
            return Vec3(right.x + ((left.x - right.x) >> 1), right.y + ((left.y - right.y) >> 1),
                        right.z + ((left.z - right.z) >> 1));
        }
    }
    return right;
}

void Player::setVictoryTarget(fx32 x, fx32 y, fx32 z)
{
    victoryState.target.x = x;
    victoryState.target.y = y;
    victoryState.target.z = z;
}

void Player::doVictoryTransition(u32 playerID)
{
    if (playerID == 0)
        transitVictory();
}

inline void Player::stopOnTurntable()
{
    velH = 0;
    targetVelH = 0;
    if (!(collisionFlag & TOUCHES_GROUND) && velocity.y > 0)
        velocity.y = 0;
    subActionFlag |= SUB_ACTION_RELEASE_KEYS;
    subActionFlag |= SUB_ACTION_TURNTABLE;
}

// These two are asked for every frame, until the player has stopped and the transition begins.
s32 Player::doTurntableTransition()
{
    stopOnTurntable();
    if (!(subActionFlag & SUB_ACTION_TURNTABLE_STANDING))
        return false;
    transitTurntable();
    return true;
}

s32 Player::doTurntableTurnTransition(fx32 x)
{
    stopOnTurntable();
    if (!(subActionFlag & SUB_ACTION_TURNTABLE_STANDING))
        return false;
    direction = position.x > x ? LEFT : RIGHT;
    transitTurntableTurn();
    return true;
}

void Player::setPerspectiveTransform(fx32 scale, const Vec3s& rotation, const Vec3& position)
{
    perspectiveScale = scale;
    lastRotation = rotation;
    this->rotation = rotation;
    this->position = position;
}

bool Player::leaveTransition()
{
    tryLeaveTransition();
    return true;
}

inline bool Player::canEnterTransition() const
{
    return constrainedMovement != CONSTRAINED_SHOCKED && !transitioningFlag
        && transitionState != &Player::viewTransitState;
}

bool Player::tryEnterBossTransition(bool visible)
{
    if (currentPowerup != runtimePowerup || powerupSwitchStep != 0 || !canEnterTransition())
        return false;
    enterTransition(visible);
    return true;
}

bool Player::trySwim()
{
    if (!isFree())
        return false;
    u32 noStroke = true;
    switchMainState(&Player::swimState, &noStroke);
    return true;
}

bool Player::tryEnterTransition(bool visible)
{
    if (currentPowerup != runtimePowerup || powerupSwitchStep != 0 || isUnhurtable() || !canEnterTransition())
        return false;
    enterTransition(visible);
    return true;
}

// Something heavy came down on it; false while it is still flat from the last time.
bool Player::stomp()
{
    if (stompState > 1)
        return false;
    stompState = 2;
    return true;
}

// Something holds it by its right hand.
void Player::updatePosition(const Vec3& position, s16 rotationY, u8 direction)
{
    Vec2 offset;
    offset.x = position.x - this->position.x;
    fx32 toHand = this->position.y - model.nodeTransforms.rightWrist.m[3][1];
    offset.y = position.y + toHand - this->position.y;
    // BUG: with a way of more than 8 it lands behind the place and not before it.
    Math::lerpFx32(offset.x, 0, FX32(0.5), FX32(8), FX32(8));
    Math::lerpFx32(offset.y, 0, FX32(0.5), FX32(8), FX32(8));
    this->position.x = position.x + offset.x;
    this->position.y = offset.y + (position.y + toHand);
    this->position.z = position.z;
    velocity.x = this->position.x - lastPosition.x;
    velocity.y = this->position.y - lastPosition.y;
    velocity.z = this->position.z - lastPosition.z;
    rotation.y = rotationY;
    this->direction = direction;
    tryUpdateCollision(false);
}

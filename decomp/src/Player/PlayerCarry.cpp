// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Game/StageEntity.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Player/PlayerAnimations.hpp"

enum { OBJECT_BOB_OMB = 0x23, OBJECT_TRAMPOLINE = 0xED };

// When the other player carries this one: it is where that one's hands are.
void Player::updateCarriedPosition()
{
    s8 carrierID = playerID;
    if (carrierID == linkedPlayerID || carrierID >= Game::PLAYER_MAX)
        return;
    Player* carrier = Game::getPlayer(carrierID);
    Vec3 base = carrier->position;
    Game::modelMatrix = carrier->handsMatrix;
    MTX::translate(Game::modelMatrix, carrier->carriedOffset.x, carrier->carriedOffset.y, carrier->carriedOffset.z);
    position.x = base.x + Game::modelMatrix.m[3][0];
    position.y = base.y + Game::modelMatrix.m[3][1];
    position.z = base.z + Game::modelMatrix.m[3][2];
    rotation = carrier->rotation;
    direction = carrier->direction;
}

bool Player::throwState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        if (collisionFlag & TOUCHES_WATER && !(collisionFlag & TOUCHES_GROUND)) {
            setAnimation(ANIM_SWIM_THROW, false, FRAME_RESTART, FX32(1), 0);
            throwFrame = 12;
        } else {
            setAnimation(ANIM_CARRY_THROW, false, FRAME_RESTART, FX32(1), 0);
            throwFrame = 5;
        }
        throwDirection = direction;
        rotation.y = getDirectionalRotation(direction);
        playSFXUnique(throwSFXs[characterID][Net::getRandomBelow(2)], &position);
        physicsFlag |= PHYSICS_NO_SWIM_START;
        break;

    case STEP_END:
        releaseHeldActor();
        actionFlag &= ~ACTION_LOCK_CARRIED_ACTOR;
        actionFlag &= ~ACTION_CARRYING_LOCKED;
        actionFlag &= ~ACTION_RELEASED_ACTOR;
        physicsFlag &= ~PHYSICS_NO_SWIM_START;
        break;

    default:
        if (isBodyAnimationCompleted()) {
            subActionFlag &= ~SUB_ACTION_CARRYING;
            if (collisionFlag & TOUCHES_GROUND) {
                endCarrying();
            } else if (velocity.y < 0) {
                switchMainState(&Player::jumpState, NULL);
            } else {
                JumpState jump;
                jump.force = velocity.y;
                jump.triggerSFX = false;
                jump.noConsecutive = true;
                jump.allowZeroForce = false;
                switchMainState(&Player::jumpState, &jump);
            }
            return true;
        }
        if (getJumpKeyPressed() && collisionFlag & TOUCHES_GROUND) {
            beginJump();
            playJumpSFX();
            collisionFlag &= ~TOUCHES_GROUND;
        }
        if (getBodyAnimationFrame() >= throwFrame && linkedActor != NULL) {
            if (linkedActor->actorType == ACTOR_STAGE_ENTITY) {
                StageEntity* entity = (StageEntity*)linkedActor;
                entity->carriedAction |= StageEntity::CARRIED_RELEASE | StageEntity::CARRIED_THROW;
                entity->releaseForceX = FX32(3.5625);
                entity->releaseForceY = 0;
                entity->playerDirection = throwDirection;
            }
            removeLinkedActor(*linkedActor);
            actionFlag &= ~ACTION_LOCK_CARRIED_ACTOR;
        }
        updateAnimation();
        break;
    }
    return true;
}

bool Player::pickUpSwimmingState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        setAnimation(ANIM_PADDLE_CARRY, false, FRAME_RESTART, FX32(1), 0);
        physicsFlag |= PHYSICS_NO_SWIM_START;
        break;

    case STEP_END:
        physicsFlag &= ~PHYSICS_NO_SWIM_START;
        break;

    default:
        if (isBodyAnimationCompleted()) {
            switchMainState(&Player::swimState, NULL);
            return true;
        }
        updateAnimation();
        turnToDirection(false);
        break;
    }
    return true;
}

bool Player::pickUpState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        setAnimation(ANIM_CARRY_START, false, FRAME_RESTART, FX32(1), 0);
        setBodyAnimationFrame(6);
        actionFlag &= ~ACTION_RELEASED_ACTOR;
        actionFlag &= ~ACTION_LOCK_CARRIED_ACTOR;
        actionFlag &= ~ACTION_CARRYING_LOCKED;
        break;

    case STEP_END:
        break;

    default:
        if (isBodyAnimationCompleted()) {
            endCarrying();
            return true;
        }
        updateAnimation();
        turnToDirection(false);
        break;
    }
    return true;
}

// Whether it throws what it carries. A Bob-omb or a trampoline is put down instead when the player stands.
bool Player::tryThrow()
{
    if (!(subActionFlag & SUB_ACTION_CARRYING) || actionFlag & ACTION_LOCK_CARRIED_ACTOR)
        return false;

    bool letGo;
    if (linkedActor->actorType == ACTOR_PLAYER) {
        if (Game::holdKeyMode == Game::HOLD_BY_RUN_KEYS || Game::holdKeyMode == Game::HOLD_MODE_3)
            letGo = getActionKeysHeld() == 0;
        else
            letGo = getActionKeysPressed() != 0;
    } else {
        if (Game::holdKeyMode == Game::HOLD_BY_RUN_KEYS || Game::holdKeyMode == Game::HOLD_MODE_3
            || Game::holdKeyMode == Game::HOLD_MODE_4)
            letGo = getCarryKeysHeld() == 0;
        else
            letGo = getCarryKeysPressed() != 0;
    }

    if (letGo) {
        actionFlag |= ACTION_RELEASED_ACTOR;
        if (linkedActor != NULL) {
            if ((linkedActor->id == OBJECT_BOB_OMB || linkedActor->id == OBJECT_TRAMPOLINE)
                && MATH_ABS(velH) < FX32(1) && mainState == &Player::idleState) {
                releaseHeldActor();
            } else {
                switchMainState(&Player::throwState, NULL);
                return true;
            }
        }
    }
    return false;
}

void Player::startCarrying(StageActor& actor, bool locked)
{
    setLinkedActor(&actor);
    subActionFlag |= SUB_ACTION_CARRYING;
    if (locked) {
        actionFlag |= ACTION_LOCK_CARRIED_ACTOR;
        actionFlag |= ACTION_CARRYING_LOCKED;
        actionFlag |= ACTION_RELEASED_ACTOR;
        setupCarryPartialAnimation(true);
    } else {
        actionFlag &= ~ACTION_RELEASED_ACTOR;
        actionFlag &= ~ACTION_LOCK_CARRIED_ACTOR;
        actionFlag &= ~ACTION_CARRYING_LOCKED;
        setupCarryPartialAnimation(false);
    }
    if (mainState == &Player::swimState)
        switchMainState(&Player::pickUpSwimmingState, (void*)locked);
    else if (velH == 0)
        switchMainState(&Player::pickUpState, (void*)locked);
}

void Player::endCarrying()
{
    if (collisionFlag & TOUCHES_WATER) {
        collisionFlag &= ~TOUCHES_GROUND;
        velocity.y = FX32(1);
        switchMainState(&Player::swimState, NULL);
    } else {
        switchMainState(&Player::idleState, NULL);
    }
}

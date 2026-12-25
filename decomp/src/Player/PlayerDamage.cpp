// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"
#include "Game/StageItems.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerSounds.hpp"

// What throws the player about and what hurts it.

#define PLAYER_BUMP_VELOCITY FX32(3.25)         // in the air there is no state for it: only the speed changes
#define BUMP_VELOCITY FX32(2.5)
#define DAMAGE_COOLDOWN 127

void Player::setMiniWaterWalk()
{
    if (isMini() && !(collisionFlag & TOUCHES_WATER))
        physicsFlag |= PHYSICS_WALKING_ON_WATER;
}

// When the game goes on without this player it watches the other one.
void Player::endDeathTransition()
{
    if (Game::isVS()) {
        if (transitionFlag & TRANSITION_MATCH_LOST)
            return;
        if (onDefeated()) {
            tryReleaseHeldActor();
            switchTransitionState(&Player::viewTransitState, (void*)true);
        }
    } else if (onDefeated()) {
        tryReleaseHeldActor();
        switchTransitionState(&Player::viewTransitState, (void*)true);
    }
}

void Player::checkPitDeath()
{
    if (subActionFlag & SUB_ACTION_NO_PIT_DEATH || constrainedMovement == CONSTRAINED_CANNON)
        return;
    if (isOutOfViewVertical(boundingBox, linkedPlayerID) && !Game::getPlayerDead(linkedPlayerID))
        switchTransitionState(&Player::pitDeathTransitState, NULL);
}

void Player::updateSurfaceRotation()
{
    s16 angle = 0;
    velocity.z = 0;
    if (collisionMgr.attached)
        angle = collisionMgr.surfaceAngle;
    Math::lerp(rotation.z, 0, 10, 0x2000, 0x400);
    Math::lerp(rotationAngle, angle, 100, 0x2000, 0x800);
}

bool Player::trySlide()
{
    if (velH <= 0 && environmentFlag & ENVIRONMENT_LEFT_END)
        return false;
    if (!(collisionFlag & TOUCHES_WATER) && collisionFlag & TOUCHES_GROUND && mainState != &Player::slideState) {
        switchMainState(&Player::slideState, NULL);
        return true;
    }
    return false;
}

void Player::winMatch()
{
    physicsFlag |= PHYSICS_MATCH_WON;
    Player* loser = linkedPlayerID == 0 ? Game::getPlayer(1) : Game::getPlayer(0);
    loser->transitionFlag |= TRANSITION_MATCH_LOST;
}

void Player::grabFlagpole(const Vec3& position)
{
    actionFlag |= ACTION_FLAGPOLE_GRAB;
    entrancePosition = position;
}

bool Player::isNotClimbing()
{
    return mainState != &Player::climbState && mainState != &Player::fenceTurnState
        && mainState != &Player::fenceSlamState && hitsTiles == true;
}

// As if it stood on the ground, wherever it is.
bool Player::doBossBump(const Vec2& velocity)
{
    tryReleaseHeldActor();
    playSFXUnique(SFX_HIT_WALL, &position);
    collisionFlag |= TOUCHES_GROUND;
    this->velocity.y = 0;
    switchMainState(&Player::bumpedState, (void*)&velocity);
    return false;
}

bool Player::doBump(const Vec2& velocity)
{
    if (mainState == &Player::bumpedState)
        return false;
    tryReleaseHeldActor();
    playSFXUnique(SFX_HIT_WALL, &position);
    switchMainState(&Player::bumpedState, (void*)&velocity);
    return true;
}

bool Player::doPlayerBump(const Vec2& velocity, bool groundPounded)
{
    if (mainState == &Player::playerBumpState)
        return false;
    tryReleaseHeldActor();
    playSFXUnique(SFX_HIT_WALL_2, &position);
    PlayerBumpArg bump;
    bump.velocity = &velocity;
    bump.groundPounded = groundPounded;
    switchMainState(&Player::playerBumpState, &bump);
    return true;
}

bool Player::tryPlayerBump(const Vec2& velocity)
{
    if (collisionFlag & TOUCHES_GROUND) {
        doPlayerBump(velocity, false);
    } else {
        velH = velocity.x < 0 ? -PLAYER_BUMP_VELOCITY : PLAYER_BUMP_VELOCITY;
        targetVelH = velH;
    }
    return false;
}

bool Player::tryBump(const Vec2& velocity)
{
    if (collisionFlag & TOUCHES_GROUND) {
        tryReleaseHeldActor();
        playSFXUnique(SFX_HIT_WALL, &position);
        switchMainState(&Player::bumpedState, (void*)&velocity);
    } else {
        velH = velocity.x < 0 ? -BUMP_VELOCITY : BUMP_VELOCITY;
        targetVelH = velH;
    }
    return false;
}

bool Player::tryCrouch()
{
    if (collisionFlag & TOUCHES_GROUND)
        switchMainState(&Player::pressedDownState, NULL);
    else if (velocity.y > 0)
        velocity.y = 0;
    return false;
}

bool Player::dealDamage(StageActor& actor, fx32 velocityX, fx32 velocityY, PlayerDamageType type)
{
    if (currentPowerup != runtimePowerup || isSwitchingPowerup())
        return false;
    if (mainState == &Player::fenceTurnState || mainState == &Player::hangMiniState)
        return false;
    if (isUnhurtable() || physicsFlag & PHYSICS_TORNADO || isStarman() || isMega())
        return false;
    return damage(&actor, velocityX, velocityY, type);
}

bool Player::damage(StageActor* actor, fx32 velocityX, fx32 velocityY, PlayerDamageType type)
{
    if (constrainedMovement == CONSTRAINED_SHOCKED || constrainedMovement == CONSTRAINED_DAMAGED)
        return false;
    if (physicsFlag & PHYSICS_MATCH_WON)
        return false;
    tryReleaseHeldActor();
    switch (type) {
    case DAMAGE_LAVA:
        switchTransitionState(&Player::lavaDeathTransitState, NULL);
        break;

    case DAMAGE_ELECTRIC:
        switchMainState(&Player::electrocutedState, NULL);
        break;

    case DAMAGE_POISON:
        switchTransitionState(&Player::poisonDeathTransitState, NULL);
        break;

    case DAMAGE_DEATH:
        switchTransitionState(&Player::standardDeathTransitState, NULL);
        break;

    case DAMAGE_PIT:
        switchTransitionState(&Player::pitDeathTransitState, NULL);
        break;

    case DAMAGE_HIT:
    case DAMAGE_BUMPED:
    default:
        if (currentPowerup == POWERUP_SMALL || currentPowerup == POWERUP_MINI) {
            switchTransitionState(&Player::standardDeathTransitState, NULL);
        } else {
            Stage::dropBattleStars(*this, false, false);
            losePowerup();
            if (type == DAMAGE_BUMPED) {
                onEntityBump(actor, velocityX, velocityY);
            } else {
                damageCooldown = DAMAGE_COOLDOWN;
                if (mainState == &Player::buriedState)
                    switchMainState(&Player::buriedDamageState, NULL);
            }
        }
        emptyBumpFunc();
        break;
    }
    actionFlag |= ACTION_DAMAGED;
    endParalysis();
    return true;
}

void Player::tryReleaseHeldActor()
{
    if (isHoldingActor())
        releaseHeldActor();
}

void Player::releaseHeldActor()
{
    if (linkedActor == NULL)
        return;
    if (linkedActor->actorType == ACTOR_STAGE_ENTITY) {
        StageEntity* entity = (StageEntity*)linkedActor;
        entity->carriedAction |= StageEntity::CARRIED_RELEASE;
        entity->playerDirection = direction;
    }
    removeLinkedActor(*linkedActor);
}

// Thrown forward by something behind it, otherwise backward.
void Player::onEntityBump(StageActor* actor, fx32 velocityX, fx32 velocityY)
{
    BumpedArg bump;
    bump.velocity.x = velocityX;
    bump.velocity.y = velocityY;
    if (actor != NULL)
        bump.kind = (actor->position.x - position.x) * unitDirection[direction] < 0 ? BUMPED_FORWARD : BUMPED_BACKWARD;
    else
        bump.kind = BUMPED_BACKWARD;
    rotation.y = getDirectionalRotation(direction);
    switchMainState(&Player::entityBumpState, &bump);
}

void Player::losePowerup()
{
    switch (currentPowerup) {
    case POWERUP_FIRE:
    case POWERUP_MEGA:
    case POWERUP_SHELL:
    case 6:
        requestPowerupSwitch(POWERUP_SUPER);
        break;

    case POWERUP_SMALL:
    case POWERUP_SUPER:
    case POWERUP_MINI:
    default:
        requestPowerupSwitch(POWERUP_SMALL);
        break;
    }
}

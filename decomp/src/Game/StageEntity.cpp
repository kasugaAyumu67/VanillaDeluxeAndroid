// ov000
#include "Game/StageEntity.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"

const fx16 StageEntity::groundPoundedSpeed[2] = { FX16(4), FX16(-4) };

const fx16 StageEntity::throwSpeed[2] = { FX32(2.5), FX32(-2.5) };
const fx32 StageEntity::stoppedSpeed[2] = { FX32(0.375), FX32(-0.375) };
const fx32 StageEntity::releaseSpeed[3] = { 0, FX32(0.0625), FX32(2) };
const CollisionMgr::LineSensorH StageEntity::shellBottomSensor(CollisionMgr::SENSOR_LINE | CollisionMgr::SENSOR_COINS
    | CollisionMgr::SENSOR_COIN_OUTLINES, FX32(-3), FX32(2), 0);

inline bool StageEntity::isCenterInWall() const
{
    Vec3 center = Vec3::add(position, centerOffset);
    return CollisionMgr::getSolidTileType(center.x, center.y) != 0;
}

inline bool StageEntity::defeatCrushed(s32 playerID)
{
    if (!checkCrushed())
        return false;
    getScorePointsRegular(1, 0, FX32(24), playerID);
    onFatalDamage();
    return true;
}

inline bool StageEntity::defeatReleasedInWall(s32 playerID)
{
    if (!updateCarriedCollision())
        return false;
    activeCollider.unlink();
    SND::playSFX(SFX_HIT, &position);
    getScorePointsRegular(1, 0, FX32(24), playerID);
    defeat(0, FX32(3), FX32(-0.1875), 0);
    updateAnimation();
    return true;
}

inline void StageEntity::turnAround()
{
    direction ^= 1;
    velocity.x = -velocity.x;
    targetVelocity.x = -targetVelocity.x;
}

s32 StageEntity::onUpdate()
{
    updateFireballWiggle();
    if (updateStateID == UPDATE_MAIN)
        return updateMain();
    if (updateStateID == UPDATE_STATE1)
        return updateState1();
    if (updateStateID == UPDATE_DEFEATED)
        return updateDefeated();
    if (updateStateID == UPDATE_DEFEATED_MEGA)
        return updateDefeatedMega();
    if (updateStateID == UPDATE_FENCE_TURNING)
        return updateFenceTurning();
    if (updateStateID == UPDATE_CARRIED)
        return updateCarried();
    if (updateStateID == UPDATE_RELEASED)
        return updateReleased();
    if (updateStateID == UPDATE_DROPPED)
        return updateDropped();
    if (updateStateID == UPDATE_DROPPED_HEAVY)
        return updateDroppedHeavy();
    if (updateStateID == UPDATE_ROLLING)
        return updateRolling();
    updateStateID = UPDATE_MAIN;
    return updateMain();
}

bool StageEntity::updateRolling()
{
    Player& player = *Game::getPlayer(linkedPlayerID);
    platformMgr.flags &= ~PlatformMgr::NOT_CARRIED_SIDEWAYS;
    if (Game::isVS() && isCenterInWall()) {
        onFatalDamage();
        return true;
    }
    applyMovement();
    updateSideSensors();
    updateBottomSensor();
    updateTopSensor();
    if (defeatCrushed(linkedPlayerID))
        return true;

    if (kickedInWall) {                 // until it is out of the wall or the player lands
        kickedInWallDistance += velocity.x;
        if (MATH_ABS(kickedInWallDistance) > FX32(12)) {
            kickedInWall = false;
        } else if (player.collisionFlag & Player::TOUCHES_GROUND) {
            kickedInWall = false;
            playerCollisionCooldown[linkedPlayerID] = 5;
        }
    }
    if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
        velocity.y = FX32(-0.625);
    else if (collisionMgr.collisionResult & CollisionMgr::CEILING_ANY)
        velocity.y = FX32(-0.625);
    if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
        turnAround();
        velocity.y -= FX32(0.8125);
        SND::playSFX(SFX_SHELL_BOUNCE, &position);
    }
    updateLiquids(FX32(-0.1875));
    if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
        updateHorizontalVelocity();
    updateVerticalVelocity();
    rotation.y += directionalRotationYVelocity[direction];
    updateAnimation();
    destroyInactive(properties & KEEP_INACTIVE ? INACTIVE_KEEP : 0);
    return true;
}

void StageEntity::shellStopped()
{
    if (kickedInWall)
        velocity.x = stoppedSpeed[direction];
    else
        scoreCombo = 0;
    stopAttack(AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_BULLET));
    kickedInWall = false;
    accelH = 0;
    targetVelocity.x = 0;
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    properties &= ~PROPERTY_1;
    updateStateID = UPDATE_MAIN;
}

void StageEntity::shellKicked()
{
    Player& player = *Game::getPlayer(linkedPlayerID);
    activeCollider.layerID = player.activeCollider.layerID;
    collisionMgr.layerID = player.activeCollider.layerID;
    if (!(player.collisionFlag & Player::TOUCHES_GROUND) && player.velocity.y < 0) {
        Vec2 ahead(getCenterX() + unitDirection[getDirectionOf(velocity.x)] * FX32(16), getCenterY());
        if (CollisionMgr::getSolidTileType(ahead.x, ahead.y) != 0) {
            u32 inTile = getCenterX() & 0xFFFF;
            if (inTile > FX32(0.25) && inTile <= FX32(8) && MATH_ABS(velocity.x) < FX32(2.75))
                kickedInWall = true;
        }
    }
    if (kickedInWall) {
        kickedInWallDistance = 0;
        velocity.x = pushedKickSpeed[direction];
        playerCollisionCooldown[linkedPlayerID] = 5;
    } else {
        playerCollisionCooldown[linkedPlayerID] = 16;
    }
    startAttack(AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_BULLET), shellActiveCallback);
    accelH = FX32(0.0625);
    accelV = FX32(-0.1875);
    targetVelocity.x = velocity.x;
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
}

void StageEntity::shellStarted(Player& player)
{
    linkedPlayerID = player.linkedPlayerID;
    getScorePointsRegular(player.cycleStandardScoreCombo(), 0, FX32(24), linkedPlayerID);
    Vec3 place((collisionSelfPos.x + collisionActorPos.x) >> 1, (collisionSelfPos.y + collisionActorPos.y) >> 1, FX32(512));
    Particle::Handler::createParticle(0xD2, place);
    Particle::Handler::createParticle(0xD3, place);
    direction = isBehindTarget(player);
    fx32 speed = throwSpeed[direction];
    if (direction == getDirectionOf(player.velocity.x))
        speed += player.velocity.x >> 1;
    velocity.x = speed;
    SND::playSFX(SFX_HIT, &position);
    shellKicked();
    updateStateID = UPDATE_ROLLING;
}

bool StageEntity::updateDroppedHeavy()
{
    updateVerticalVelocity();
    applyMovement();
    updateBottomSensor();
    updateTopSensor();
    updateSideSensors();
    if (defeatCrushed(linkedPlayerID))
        return true;

    if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
        updateBounce(FX32(0.1875), FX32(0.5), FX32(0.5));
        if (velocity.y == 0) {
            updateStateID = UPDATE_MAIN;
            velocity.x = 0;
            thrownStop();
            linkedPlayerID = -1;
        }
    } else if (collisionMgr.collisionResult & CollisionMgr::CEILING_ANY) {
        velocity.y = FX32(-0.8125);
    }
    if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
        fx32 speed = MATH_ABS(velocity.x) >> 1;
        velocity.x = -velocity.x;
        if (speed < FX32(1))
            speed = FX32(1);
        velocity.x = velocity.x < 0 ? -speed : speed;
    }
    updateLiquids(FX32(-0.1875));
    updateAnimation();
    return true;
}

bool StageEntity::updateDropped()
{
    if (Game::isVS() && isCenterInWall()) {
        onFatalDamage();
        return true;
    }
    updateVerticalVelocity();
    applyMovement();
    updateBottomSensor();
    updateTopSensor();
    updateSideSensors();
    if (defeatCrushed(linkedPlayerID))
        return true;

    if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
        if (thrownFlag == true && properties & IS_SHELL) {
            updateStateID = UPDATE_ROLLING;
            updateAnimation();
            thrownStop();
            shellKicked();
            return true;
        }
        updateBounce(FX32(0.1875), FX32(0.5), FX32(0.5));
        if (velocity.y == 0) {
            updateStateID = UPDATE_MAIN;
            velocity.x = 0;
            thrownStop();
            linkedPlayerID = -1;
            updateAnimation();
            return true;
        }
    } else if (collisionMgr.collisionResult & CollisionMgr::CEILING_ANY) {
        velocity.y = FX32(-0.8125);
    }
    if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
        turnAround();
        SND::playSFX(SFX_SHELL_BOUNCE, &position);
    }
    updateLiquids(FX32(-0.1875));
    updateAnimation();
    destroyInactive(properties & KEEP_INACTIVE ? INACTIVE_KEEP : 0);
    return true;
}

bool StageEntity::updateReleased()
{
    updateAnimation();
    return true;
}

void StageEntity::thrownStop()
{
    stopAttack(AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_BULLET));
    accelH = 0;
    targetVelocity.x = 0;
    properties &= ~PROPERTY_1;
}

void StageEntity::thrown()
{
    playerCollisionCooldown[linkedPlayerID] = 12;
    activeCollider.config.detectGroups |= AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_BULLET);
    if (thrownFlag) {
        activeCollider.config.attack = ATTACK_ENTITY;
        activeCollider.config.callback = shellActiveCallback;
    }
}

bool StageEntity::updateCarried()
{
    if (linkedPlayerID == -1)
        return true;
    Player& player = *Game::getPlayer(linkedPlayerID);
    tryAttachToPlayerHands(FX32(4), FX32(-2), 0);
    if (carriedAction & CARRIED_RELEASE) {
        released();
        bool isThrown = (carriedAction & CARRIED_THROW) != 0;
        direction = playerDirection;
        rotation.y = directionalRotationY[direction];
        if (isThrown) {
            fx32 push = player.velocity.x >> 1;
            fx32 speed = id == 0x23 || id == 0xED ? pushedKickSpeed[direction] : throwSpeed[direction];
            if (direction == getDirectionOf(player.velocity.x))
                speed += push;
            velocity.x = speed;
            velocity.y = releaseForceY;
        } else {
            velocity.x = unitDirection[direction] * (id == 0x23 ? FX32(0.375) : releaseSpeed[releaseMode]);
            velocity.y = 0;
        }
        velocity.z = 0;
        if (defeatReleasedInWall(player.linkedPlayerID))
            return true;
        if (!(collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)))
            position.x += unitDirection[direction] * FX32(6);
        if (!isThrown)
            position.y += FX32(2);
        accelV = FX32(-0.1875);
        thrownFlag = isThrown;
        if (defeatCrushed(player.linkedPlayerID))
            return true;

        targetVelocity.x = unitDirection[direction] * FX32(6);
        targetVelocity.y = FX32(-4);
        targetVelocity.z = 0;
        carriedAction &= ~CARRIED_THROW;
        carriedAction &= ~CARRIED_RELEASE;
        if (releaseMode == RELEASE_STILL)
            updateStateID = UPDATE_RELEASED;
        else if (releaseMode == RELEASE_DROP)
            updateStateID = UPDATE_DROPPED;
        else
            updateStateID = UPDATE_DROPPED_HEAVY;
        linkedPlayerID = player.linkedPlayerID;     // released() took it
        thrown();
    }
    updateLiquids(FX32(-0.1875));
    updateAnimation();
    return true;
}

bool StageEntity::updateCarriedCollision()
{
    fx32 side = unitDirection[direction];
    collisionMgr.updateSideSensors(&side, (CollisionMgr::SensorFlags)0);
    if (properties & IS_SHELL) {
        Vec3 center = position;
        VEC_Add(&center, &centerOffset, &center);
        if (CollisionMgr::getSolidTileType(center.x, center.y) != 0)
            return true;
    }
    return false;
}

bool StageEntity::tryGrab(Player& player)
{
    if (!player.carry(*this))
        return false;
    linkedPlayerID = player.linkedPlayerID;
    updateStateID = UPDATE_CARRIED;
    grabbed();
    return true;
}

void StageEntity::released()
{
    if (linkedPlayerID == -1)
        return;
    Game::getPlayer(linkedPlayerID)->removeLinkedActor(*this);
    stopAttack(AC_BIT(GROUP_BULLET));
    linkedPlayerID = -1;
    platformMgr.setPlatform(NULL);
    collisionMgr.collisionResult = CollisionMgr::NOTHING;
    properties &= ~PROPERTY_1;
}

void StageEntity::grabbed()
{
    backLayer = !Game::getPlayer(linkedPlayerID)->isInFrontOfFence();
    activeCollider.layerID = layerFlag[backLayer];
    collisionMgr.layerID = layerFlag[backLayer];
    startAttack(AC_BIT(GROUP_BULLET), entityAsWeaponActiveCallback);
}

bool StageEntity::updateFenceTurning()
{
    return true;
}

void StageEntity::switchFenceLayer()
{
    updateStateID = UPDATE_MAIN;
    backLayer ^= 1;
    activeCollider.layerID = layerFlag[backLayer];
    position.z = layerPosition[backLayer];
    fenceSwitchDirection();
}

void StageEntity::fenceTurning()
{
    if (updateStateID != UPDATE_MAIN)
        return;
    updateStateID = UPDATE_FENCE_TURNING;
    fenceDisableCollision();
}

void StageEntity::fenceSwitchDirection()
{
    direction ^= 1;
    velocity.x = -velocity.x;
    activeCollider.config.callback = damagePlayerCallback;
}

void StageEntity::fenceDisableCollision()
{
    activeCollider.config.callback = NULL;
}

bool StageEntity::updateDefeatedMega()
{
    if (relativeDefeatSpin && direction != RIGHT)
        rotation.x -= 0xC00;
    else
        rotation.x += 0xC00;
    applyVelocity();
    updateVerticalVelocity();
    updateAnimation();
    destroyInactive(properties & KEEP_INACTIVE ? INACTIVE_KEEP : 0);
    return true;
}

bool StageEntity::updateDefeated()
{
    if (relativeDefeatSpin && direction != RIGHT)
        rotation.x -= 0x300;
    else
        rotation.x += 0x300;
    updateVerticalVelocity();
    applyMovement();
    updateLiquids(FX32(-0.1875));
    updateAnimation();
    destroyInactive(properties & KEEP_INACTIVE ? INACTIVE_KEEP : 0);
    return true;
}

bool StageEntity::updateState1()
{
    return true;
}

bool StageEntity::updateMain()
{
    return true;
}

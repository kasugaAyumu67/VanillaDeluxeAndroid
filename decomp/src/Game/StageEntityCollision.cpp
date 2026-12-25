// ov000
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

const u16 StageEntity::simplePlayerCollisionFlags[2] = { 1, 2 };
const u16 StageEntity::simplePlayerSpecialCollisionFlags[2] = { 0x10, 0x20 };
const s16 StageEntity::pushedKickSpeed[2] = { FX32(3), FX32(-3) };

// By the area's setting: normally, in liquids or behind a fence, in quicksand.
const u8 StageEntity::spritePriorities[4][4] = {
    { OAM::PRIORITY_0, OAM::PRIORITY_1, OAM::PRIORITY_2, OAM::PRIORITY_2 },
    { OAM::PRIORITY_1, OAM::PRIORITY_2, OAM::PRIORITY_3, OAM::PRIORITY_3 },
    { OAM::PRIORITY_2, OAM::PRIORITY_3, OAM::PRIORITY_3, OAM::PRIORITY_3 },
    { OAM::PRIORITY_3, OAM::PRIORITY_3, OAM::PRIORITY_3, OAM::PRIORITY_3 }
};

u32 StageEntity::rowsInUse;

const ObjectBank& Stage::getObjectBank(u16 objectID)
{
    return objectBanks[objectID];
}

u8 StageEntity::getSpriteFlags(u16 spritePriority) const
{
    if (spritePriority == 0)
        spritePriority = Stage::stageBlocks.header->spritePriority;
    u32 place = 0;
    if (liquidFlag != 0 || backLayer)
        place = 1;
    else if (quicksandFlag)
        place = 2;
    u8 flags = spritePriorities[0][(u16)(spritePriority * 4) + place];
    if (manualTimerA != 0)
        flags += OAM::PRIORITY_1;
    return flags;
}

Vec3 StageEntity::normalizeSafe(Vec3& v) const
{
    if (v.x == 0 && v.y == 0 && v.z == 0)
        return v;
    v.normalize();
    return v;
}

void StageEntity::clearRowInUse(u32 row)
{
    rowsInUse &= ~(1 << (row & 31));
}

void StageEntity::setRowInUse(u32 row)
{
    rowsInUse |= 1 << (row & 31);
}

void StageEntity::assignView(const Vec3& position)
{
    viewID = StageView::getAt(position);
}

bool StageEntity::isPlayerInZone(const Player& player, u8 zoneID) const
{
    Rectangle<fx32> zone;
    StageZone::get(zoneID, &zone);
    Vec3& place = const_cast<Vec3&>(player.position);
    place.x &= Game::wrapX;
    return zone.x <= place.x && place.x <= zone.x + zone.width
        && zone.y >= place.y && place.y >= zone.y - zone.height;
}

StageEntity::ShellStop StageEntity::stopPlayerInShell(ActiveCollider& collider, Player& player)
{
    if (player.getShellState() != SHELL_IDLE)
        return NOT_IN_SHELL;
    fx32 distance = collider.intersectionDistX[GROUP_PLAYER];
    if ((distance > 0 && player.velH > 0) || (distance < 0 && player.velH < 0)) {
        player.velH = 0;
        return STOPPED_SHELL;
    }
    return IN_SHELL;
}

void StageEntity::damagePlayer(ActiveCollider& self, Player& player)
{
    if (player.isUnhurtable() || player.getShellState() == SHELL_IDLE)
        return;
    player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

void StageEntity::entityCollision(ActiveCollider& self, StageActor& actor)
{
}

bool StageEntity::playerCollision(ActiveCollider& self, ActiveCollider& other)
{
    Player& player = static_cast<Player&>(*other.owner);
    isBehindTarget(player);         // for nothing
    if (player.actorType != ACTOR_PLAYER)
        return false;
    if (player.isMega() && setMegaCollision(player))
        return true;
    if (Game::playerStarmanTimer[player.linkedPlayerID] > 1 && setStarmanCollision(player))
        return true;
    if (player.actionFlag & Player::ACTION_GROUND_POUNDING && setGroundPoundCollision(player))
        return true;
    if (player.getShellState() == SHELL_SLIDING && setBlueShellCollision(player))
        return true;
    if (player.subActionFlag & Player::SUB_ACTION_SLIDING && self.config.detectAttacks & AC_BIT(ATTACK_SLIDING)
        && setSlidingCollision(player))
        return true;
    if (player.isDrillSpinning() && setSpinDrillCollision(player))
        return true;
    if (other.config.group == GROUP_PLAYER_SPECIAL) {
        if (other.config.attack == ATTACK_FENCE_SLAM)
            return setFenceSlamCollision(player);
        if (other.config.attack != ATTACK_SLIDING && setStarmanCollision(player))
            return true;
    }
    return false;
}

void StageEntity::damagePlayerCallback(ActiveCollider& self, ActiveCollider& other)
{
    StageEntity& entity = static_cast<StageEntity&>(*self.owner);
    StageActor& actor = *other.owner;
    entity.collisionSelfPos = self.intersectionCenter;
    entity.collisionActorPos = other.intersectionCenter;

    if (actor.actorType == ACTOR_STAGE_ENTITY) {
        if (self.collidedAttacks & AC_ALL_ATTACKS)
            self.collisionState |= ActiveCollider::DONE;
        else
            entity.entityCollision(self, actor);
        return;
    }
    if (actor.actorType != ACTOR_PLAYER)
        return;
    if (isBelowCamera(entity.position.y, self, actor.linkedPlayerID))
        return;
    if (entity.playerCollisionCooldown[actor.linkedPlayerID] != 0)
        return;
    entity.playerCollisionCooldown[actor.linkedPlayerID] = 5;
    if (entity.playerCollision(self, other)) {
        entity.collisionData = self.sharedData;
        self.collisionState |= ActiveCollider::DONE;
        return;
    }
    if (other.collidedGroups & AC_BIT(GROUP_PLAYER_SPECIAL))
        return;
    entity.damagePlayer(self, static_cast<Player&>(actor));
}

bool StageEntity::isBelowCamera(fx32 positionY, ActiveCollider& collider, s8 playerID)
{
    return -(positionY + collider.config.rect.y - collider.config.rect.halfHeight) < Stage::cameraY[playerID];
}

bool StageEntity::setGroundPoundCollision(const Player& player)
{
    if (properties & NO_GROUND_POUND || player.currentPowerup == POWERUP_MINI)
        return false;
    collisionDirection = getDirectionOf(getCenterX() - player.getCenterX());
    linkedPlayerID = player.linkedPlayerID;
    collisionType |= COLLISION_GROUND_POUND;
    return true;
}

void StageEntity::onStageBeaten(Player& player)
{
    Vec3 place = position;
    if (properties & SURVIVES_GOAL)
        return;
    getScorePointsStageBeaten(player.cycleStandardScoreCombo(), 0, FX32(24), player.linkedPlayerID);
    VEC_Add(&place, &centerOffset, &place);
    place.y += FX32(4);
    Particle::Handler::createSmokePuff(place);
    SND::playSFX(SFX_HIT, &place);
    destroy(true);
}

void StageEntity::onMegaGroundPound()
{
    activeCollider.unlink();
    defeat(0, FX32(2), FX32(-0.1875), 0);
}

bool StageEntity::checkCrushed() const
{
    CollisionMgr::Result result = collisionMgr.collisionResult;
    if (sidesPushed == 0)
        return false;
    return (sidesPushed & PUSHED_FROM_LEFT && result & CollisionMgr::WALL_ANY_RIGHT)
        || (sidesPushed & PUSHED_FROM_RIGHT && result & CollisionMgr::WALL_ANY_LEFT)
        || (sidesPushed & PUSHED_FROM_ABOVE && result & CollisionMgr::GROUND_ANY)
        || (sidesPushed & PUSHED_FROM_BELOW && result & CollisionMgr::CEILING_ANY);
}

CollisionMgr::Result StageEntity::updateSideSensors()
{
    u8 side = getDirectionOf(position.x - collisionMgr.lastPosition.x);
    fx32 velocityX = unitDirection[side];
    CollisionMgr::Result result = collisionMgr.updateWallCollision(&velocityX, CollisionMgr::SENSOR_POINT);
    velocityX = unitDirection[side ^ 1];
    collisionMgr.updateWallCollision(&velocityX, CollisionMgr::SENSOR_RISING);
    if (sidesPushed & (PUSHED_FROM_LEFT | PUSHED_FROM_RIGHT))
        collisionMgr.updateWallCollision(&velocityX, CollisionMgr::SENSOR_POINT);
    return result;
}

CollisionMgr::Result StageEntity::updateBottomSensor()
{
    quicksandFlag = false;
    slipperyFlag = false;
    CollisionMgr::Result result = collisionMgr.updateGroundCollision();
    if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
        if (collisionMgr.getBottomModifierType() == TILE_QUICKSAND)
            quicksandFlag = true;
        if (collisionMgr.getBottomModifierType() == TILE_ICE)
            slipperyFlag = true;
        externalForce = collisionMgr.appliedForce;
    } else {
        externalForce = Vec3(0, 0, 0);
    }
    return result;
}

void StageEntity::stopMovement()
{
    velocity.x = 0;
    velocity.y = 0;
    accelV = 0;
}

bool StageEntity::checkLavaCollision(const Vec3& position) const
{
    bool touched = false;
    if (CollisionMgr::getTileType(position.x, position.y) == (TILE_HARMFUL | DAMAGE_TILE_LAVA))
        touched = true;
    else if (Stage::liquidType[Game::localPlayerID] == LIQUID_LAVA
             && Stage::liquidPosition[Game::localPlayerID] >= position.y)
        touched = true;
    if (touched)
        Particle::Handler::createLavaParticles(position);
    return touched;
}

StageEntity::CollisionResponse StageEntity::updateCollisionSensors()
{
    u32 response = 0;
    CollisionMgr::Result ground = updateBottomSensor();
    if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
        velocity.y = 0;
        response |= TOUCHES_BOTTOM;
    }
    if (collisionMgr.updateTopSensor(ground))
        response |= TOUCHES_TOP;
    if (updateSideSensors())
        response |= TOUCHES_SIDES;
    return (CollisionResponse)response;
}

bool StageEntity::checkPlayersInRange(fx32 x, fx32 y) const
{
    if (Game::getPlayerCount() == 2) {
        const Vec3& first = Game::getPlayer(0)->position;
        const Vec3& second = Game::getPlayer(1)->position;
        return (MATH_ABS(first.x - position.x) < x && MATH_ABS(first.y - position.y) < y)
            || (MATH_ABS(second.x - position.x) < x && MATH_ABS(second.y - position.y) < y);
    }
    const Vec3& player = Game::getLocalPlayer()->position;
    return MATH_ABS(player.x - position.x) < x && MATH_ABS(player.y - position.y) < y;
}

bool StageEntity::checkPlayersInRange(fx32 x) const
{
    if (Game::getPlayerCount() == 2) {
        const Vec3& first = Game::getPlayer(0)->position;
        const Vec3& second = Game::getPlayer(1)->position;
        return MATH_ABS(first.x - position.x) < x || MATH_ABS(second.x - position.x) < x;
    }
    const Vec3& player = Game::getLocalPlayer()->position;
    return MATH_ABS(player.x - position.x) < x;
}

bool StageEntity::rotateToTarget(s16* target, s16* step)
{
    rotation.y += step[direction];
    if (target[0] > rotation.y && rotation.y > target[1])
        return false;
    rotation.y = target[direction];
    return true;
}

void StageEntity::applyFireballWiggle()
{
    if (properties & NO_FIREBALL || wiggleFactor == FX32(1)) {
        wiggleScale = scale;
        return;
    }
    wiggleScale.x = FX_Mul(wiggleFactor, scale.x);
    wiggleScale.y = FX_Mul(wiggleFactor, scale.y);
    wiggleScale.z = FX_Mul(wiggleFactor, scale.z);
}

void StageEntity::updateFireballWiggle()
{
    if (properties & NO_FIREBALL)
        return;
    if (activeCollider.collidedGroups & AC_BIT(GROUP_FIREBALL)) {
        wiggleTimer = 24;
        wiggleFactor = FX32(1);
    }
    if (wiggleTimer == 0) {
        wiggleScale = scale;
        wiggleFactor = FX32(1);
        return;
    }
    wiggleTimer--;
    if (wiggleTimer & 4)
        wiggleFactor += FX32(0.0625);
    else
        wiggleFactor -= FX32(0.0625);
}

u16 StageEntity::getActorID(u16 objectID)
{
    return Stage::objectIDTable[objectID];
}

void StageEntity::setTimedEvent(u8 eventID, s32 time, BOOL enable, u8 atEnd, BOOL playSFX)
{
    if (time == 0) {
        if (enable)
            Stage::events |= 1ULL << eventID;
        else
            Stage::events &= ~(1ULL << eventID);
        return;
    }
    Stage::eventTimers[eventID] = time * 10;
    if (enable ? !atEnd : atEnd) {
        Stage::events |= 1ULL << eventID;
        Stage::eventTimerFlags[eventID] &= ~Stage::EVENT_TURNS_ON;
    } else {
        Stage::events &= ~(1ULL << eventID);
        Stage::eventTimerFlags[eventID] |= Stage::EVENT_TURNS_ON;
    }
    if (playSFX)
        Stage::eventTimerFlags[eventID] |= Stage::EVENT_TICKS;
    else
        Stage::eventTimerFlags[eventID] &= ~Stage::EVENT_TICKS;
}

void StageEntity::destroy(bool permanent)
{
    Base::destroy();
    if (!permanent) {
        if (objectSpawnFlags)
            *objectSpawnFlags &= ~Stage::OBJECT_SPAWNED;
        return;
    }
    if (objectSpawnFlags)
        *objectSpawnFlags |= Stage::OBJECT_DESTROYED;
    if (objectRespawnTimer)
        *objectRespawnTimer = 300;
}

void StageEntity::updateBounce(fx32 thresholdY, fx32 amountX, fx32 amountY)
{
    if (!(collisionMgr.collisionResult & CollisionMgr::GROUND_ANY))
        return;
    if (amountX < FX32(1)) {
        velocity.x = FX_Mul(velocity.x, amountX);
        if (MATH_ABS(velocity.x) < FX32(0.0625))
            velocity.x = 0;
    }
    if (velocity.y >= 0)
        return;
    velocity.y = FX_Mul(-velocity.y, amountY);
    if (velocity.y < thresholdY)
        velocity.y = 0;
}

void StageEntity::entityAsWeaponActiveCallback(ActiveCollider& self, ActiveCollider& other)
{
    StageEntity& entity = static_cast<StageEntity&>(*self.owner);
    StageActor& actor = *other.owner;
    u8 side = entity.isBehindTarget(actor);
    if (!(other.config.detectAttacks & AC_BIT(ATTACK_ENTITY)))
        return;
    entity.collisionSelfPos = self.intersectionCenter;
    entity.collisionActorPos = other.intersectionCenter;

    if (actor.actorType == ACTOR_STAGE_ENTITY) {
        StageEntity& target = static_cast<StageEntity&>(actor);
        if (target.id == 0xF1)
            return;
        if (entity.linkedPlayerID != -1)
            Game::getPlayer(entity.linkedPlayerID)->removeLinkedActor(entity);
        if (entity.scoreType == SCORE_REGULAR)
            entity.getScorePointsRegular(1, 0, FX32(24), entity.linkedPlayerID);
        else if (entity.scoreType == SCORE_ENHANCED)
            entity.getScorePointsRegular(4, 0, FX32(24), entity.linkedPlayerID);
        SND::playSFX(SFX_HIT, &entity.position);
        entity.collisionDirection = side;
        entity.collisionType |= COLLISION_ENTITY;
        target.collisionDirection = side ^ 1;
        target.linkPlayer(entity.linkedPlayerID);
        target.collisionType |= COLLISION_ENTITY;
        self.collisionState |= ActiveCollider::DONE;
        return;
    }
    if (actor.actorType != ACTOR_PLAYER)
        return;
    if (isBelowCamera(entity.position.y, self, actor.linkedPlayerID))
        return;
    if (entity.playerCollisionCooldown[actor.linkedPlayerID] != 0)
        return;
    entity.playerCollisionCooldown[actor.linkedPlayerID] = 5;
    if (entity.playerCollision(self, other)) {
        entity.collisionData = self.sharedData;
        self.collisionState |= ActiveCollider::DONE;
    }
}

void StageEntity::shellActiveCallback(ActiveCollider& self, ActiveCollider& other)
{
    StageEntity& entity = static_cast<StageEntity&>(*self.owner);
    u8 side = entity.isBehindTarget(*other.owner);
    entity.collisionSelfPos = self.intersectionCenter;
    entity.collisionActorPos = other.intersectionCenter;

    if (other.owner->actorType == ACTOR_STAGE_ENTITY) {
        StageEntity& target = static_cast<StageEntity&>(*other.owner);
        if (!(other.config.detectAttacks & AC_BIT(ATTACK_ENTITY))) {
            if (self.collidedAttacks & AC_ALL_ATTACKS)
                return;
            if (!(self.collisionFlags & ActiveCollider::ATTACK_FAILED))
                return;
            if (other.config.options & AC_NO_BOUNCE || other.config.attack != ATTACK_NONE)
                return;
            // The distances are kept by group, not by player: right only for player 0.
            fx32 dx = self.intersectionDistX[entity.linkedPlayerID];
            fx32 dy = self.intersectionDistY[entity.linkedPlayerID];
            if (MATH_ABS(dy) <= MATH_ABS(dx))
                return;
            entity.direction = side;
            if (side == getDirectionOf(entity.velocity.x))
                return;
            entity.velocity.x = -entity.velocity.x;
            entity.targetVelocity.x = -entity.targetVelocity.x;
            SND::playSFX(SFX_SHELL_BOUNCE, &entity.position);
            return;
        }
        if (entity.scoreCombo < target.scoreCombo)
            return;
        if (self.collidedAttacks & AC_ALL_ATTACKS) {
            entity.collisionDirection = side;
            entity.collisionType |= COLLISION_ENTITY;
        }
        target.collisionDirection = side ^ 1;
        target.linkPlayer(entity.linkedPlayerID);
        target.collisionType |= COLLISION_ENTITY;
        self.collisionState |= ActiveCollider::DONE;
        if (target.scoreType == SCORE_NONE)
            return;
        u8 combo = entity.scoreCombo;
        if (combo < 8)
            combo++;
        entity.scoreCombo = combo;
        if (target.scoreType == SCORE_REGULAR)
            entity.getScorePointsRegular(combo, 0, FX32(24), entity.linkedPlayerID);
        else if (target.scoreType == SCORE_ENHANCED)
            entity.getScorePointsEnhanced(combo, 0, FX32(24), entity.linkedPlayerID);
        SND::playSFX(combo < 8 ? SFX_HIT + combo : SFX_HIT_LAST, &entity.position);
        return;
    }
    if (other.owner->actorType != ACTOR_PLAYER)
        return;

    Player& player = static_cast<Player&>(*other.owner);
    if (isBelowCamera(entity.position.y, self, player.linkedPlayerID))
        return;
    if (entity.playerCollisionCooldown[player.linkedPlayerID] != 0)
        return;
    entity.playerCollisionCooldown[player.linkedPlayerID] = entity.kickedInWall ? 15 : 5;
    if (entity.playerCollision(self, other)) {
        entity.collisionData = self.sharedData;
        self.collisionState |= ActiveCollider::DONE;
        return;
    }
    if (other.collidedGroups & AC_BIT(GROUP_PLAYER_SPECIAL))
        return;
    if (player.actionFlag & Player::ACTION_IN_SHELL) {
        entity.setBlueShellCollision(player);
        return;
    }
    PlayerStompType stomp = entity.updatePlayerStomp(self, FX32(0.28125), true, entity.kickedInWall);
    if (stomp != STOMP_NONE) {
        if (stomp == STOMP_NORMAL)
            entity.shellStopped();
        return;
    }
    // A player that catches up with it from behind makes it faster, once.
    if (!entity.kickedFaster && side == entity.direction && MATH_ABS(player.velocity.x) > MATH_ABS(entity.velocity.x)) {
        entity.kickedFaster = true;
        entity.targetVelocity.x = pushedKickSpeed[side] + (player.velocity.x >> 1);
        entity.velocity.x = entity.targetVelocity.x;
        entity.getScorePointsRegular(0, 0, FX32(24), entity.linkedPlayerID);
        SND::playSFX(SFX_HIT, &entity.position);
        return;
    }
    player.dealDamage(entity, 0, FX32(4), DAMAGE_HIT);
}

void StageEntity::simplePlayerActiveCallback(ActiveCollider& self, ActiveCollider& other)
{
    if (other.owner->actorType != ACTOR_PLAYER)
        return;
    StageEntity& entity = static_cast<StageEntity&>(*self.owner);
    Player& player = static_cast<Player&>(*other.owner);
    u8 playerID = player.linkedPlayerID;
    if (other.config.group == GROUP_PLAYER) {
        SimplePlayerCollision& collision = entity.simplePlayerCollision[playerID];
        collision.player = &player;
        collision.dx = self.intersectionDistX[GROUP_PLAYER];
        collision.dy = self.intersectionDistY[GROUP_PLAYER];
        entity.simplePlayerCollisionResult |= simplePlayerCollisionFlags[playerID];
        return;
    }
    SimplePlayerSpecialCollision& collision = entity.simplePlayerSpecialCollision[playerID];
    collision.player = &player;
    collision.dx = self.intersectionDistX[GROUP_PLAYER_SPECIAL];
    collision.dy = self.intersectionDistY[GROUP_PLAYER_SPECIAL];
    collision.attacks = self.collidedAttacks & AC_ALL_ATTACKS;
    entity.simplePlayerCollisionResult |= simplePlayerSpecialCollisionFlags[playerID];
}

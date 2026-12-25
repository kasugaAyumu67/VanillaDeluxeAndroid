// ov010
#include "Game/Fireball.hpp"
#include "Game/Effect.hpp"
#include "Game/Game.hpp"
#include "Game/PlayerHit.hpp"
#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"
#include "Game/StageView.hpp"
#include "Graphics/Particle.hpp"
#include "Sound/SND.hpp"

#define FALL_ACCELERATION FX32(-0.4375)
#define FALL_SPEED FX32(-4)
#define PLAYER_FAR 80                       // pixels, from a Piranha Plant
#define TOO_STEEP 0x2D16

const s16 Fireball::rotationsY[2] = { 0x4000, -0x4000 };
const fx32 Fireball::piranhaVelocitiesY[2] = { FX32(0.6875), FX32(0.3125) };
const fx32 Fireball::fireBroVelocitiesX[2] = { FX32(1.8125), FX32(-1.8125) };
const fx32 Fireball::piranhaVelocitiesX[2] = { FX32(0.6875), FX32(0.875) };
const fx32 Fireball::playerVelocitiesX[2] = { FX32(3.625), FX32(-3.625) };
const CollisionMgr::PointSensor Fireball::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor Fireball::topSensor(CollisionMgr::SENSOR_POINT, 0, FX32(8));
const CollisionMgr::PointSensor Fireball::sideSensor(CollisionMgr::SENSOR_POINT, FX32(4), FX32(4));
const FxRect Fireball::activeBox = { 0, 0, FX32(8), FX32(8) };
const AcConfig Fireball::enemyAcConfig = {
    { 0, 0, FX32(3), FX32(3) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, 0, 0, NULL
};
const AcConfig Fireball::playerAcConfig = {
    { 0, 0, FX32(3), FX32(3) }, GROUP_FIREBALL, ATTACK_FIREBALL,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_CHASER) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_BULLET)
        | AC_BIT(GROUP_DEBRIS),
    0, 0, playerActiveCallback
};
const fx32 Fireball::playerBounceVelocitiesX[CollisionMgr::STEEPNESS_COUNT][2] = {
    { FX32(3.625), FX32(3.625) },
    { FX32(3.5), FX32(3.625) },
    { FX32(3.5), FX32(3.625) },
    { FX32(3.1875), FX32(3.625) },
    { FX32(3.0625), FX32(3.625) }
};
const fx32 Fireball::playerBounceVelocitiesY[CollisionMgr::STEEPNESS_COUNT][2] = {
    { FX32(4), FX32(4) },
    { FX32(5.75), FX32(3) },
    { FX32(5.75), FX32(3) },
    { FX32(7.5), FX32(2) },
    { FX32(10.25), FX32(1) }
};
const fx32 Fireball::enemyBounceVelocitiesX[CollisionMgr::STEEPNESS_COUNT][2] = {
    { FX32(2.625), FX32(2.625) },
    { FX32(2.5), FX32(2.625) },
    { FX32(2.5), FX32(2.625) },
    { FX32(2.1875), FX32(2.625) },
    { FX32(2.0625), FX32(2.625) }
};
const fx32 Fireball::enemyBounceVelocitiesY[CollisionMgr::STEEPNESS_COUNT][2] = {
    { FX32(3), FX32(3) },
    { FX32(4.75), FX32(2) },
    { FX32(4.75), FX32(2) },
    { FX32(6.5), FX32(1) },
    { FX32(9.25), FX32(0.5) }
};

ActiveCollider Fireball::activeCollider;
PlatformMgr Fireball::platformManagers[COUNT];
CollisionMgr Fireball::collisionManagers[COUNT];

// What fire doesn't hurt.
static inline bool isFireproof(const Player& player)
{
    return player.isMega() || player.actionFlag & Player::ACTION_IN_SHELL;
}

inline bool Fireball::isOut() const
{
    return Stage::isOutsidePlayerRange(position, activeBox, viewID) || StageEntity::isOutOfView(position, activeBox, viewID);
}

inline void Fireball::burst()
{
    SND::playSFX(SFX_FIREBALL_HIT, &position);
    extinguish();
}

inline bool Fireball::hitsEnemyTarget(Player*& player) const
{
    player = activeCollider.getPlayer();
    s8 playerID = activeCollider.getPlayer()->linkedPlayerID;
    return !player->isUnhurtable() && !StageEntity::isBelowCamera(position.y, activeCollider, playerID);
}

void Fireball::destroyEnemy()
{
    if (ownerType == 0 || ownerType == 1)
        update();
    else
        extinguish();
}

bool Fireball::fireBroState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (isOut()) {
            destroy();
            return true;
        }
        CollisionMgr& collisionMgr = collisionManagers[id];
        VEC_Add(&position, &velocity, &position);
        updateVerticalVelocity();
        collisionMgr.clearCollision();
        platformManagers[id].setPlatform(NULL);
        collisionMgr.updateCombined(&position, &velocity, &ownerType, &bottomSensor, &topSensor, &sideSensor,
                                    &platformManagers[id], 0);
        if (StageEntity::checkLiquidCollision(position, lastPosition, 1, true) == LIQUID_LAVA) {
            burst();
            return true;
        }
        if (collisionMgr.collisionResult & (CollisionMgr::WALL_ANY | CollisionMgr::CEILING_ANY)) {
            burst();
            return true;
        }
        if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY
                && collisionMgr.getBottomModifierType() != TILE_QUICKSAND) {
            u32 steepness = collisionMgr.getGroundSteepness();
            bool uphill = collisionMgr.isGroundUphillAbs();
            if (collisionMgr.getGroundAngleAbs(direction) >= TOO_STEEP) {
                burst();
                return true;
            }
            applyBounceEnemy(steepness, uphill);
        }
        Player* player;
        if (updateEnemyCollider() && hitsEnemyTarget(player)) {
            if (isFireproof(*player))
                SND::playSFX(SFX_FIREBALL_HIT, &position);
            else
                hurtByNobody(*player);
            extinguish();
        }
    }
    return true;
}

void Fireball::createFireBro()
{
    rotation.y = rotationsY[direction];
    velocity.x = fireBroVelocitiesX[direction];
    velocity.y = FX32(-1.5);
    velocity.z = 0;
    accelY = FALL_ACCELERATION;
    targetVelocityY = FALL_SPEED;
    switchState(&Fireball::fireBroState, NULL);
}

bool Fireball::updateEnemyCollider()
{
    activeCollider.clearCollision();
    activeCollider.processAnonymous(position, enemyAcConfig, 0);
    return activeCollider.collidedGroups & AC_BIT(GROUP_PLAYER);
}

bool Fireball::piranhaPlantState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (isOut()) {
            destroy();
            return true;
        }
        VEC_Add(&position, &velocity, &position);
        if (StageEntity::checkLiquidCollision(position, lastPosition, 1, true) == LIQUID_LAVA) {
            burst();
            return true;
        }
        Player* player;
        if (updateEnemyCollider() && hitsEnemyTarget(player)) {
            if (isFireproof(*player))
                burst();
            else
                hurtByNobody(*player);              // and it flies on
        }
    }
    return true;
}

void Fireball::createPiranhaPlant()
{
    u8 leftwards = direction & PIRANHA_LEFT;
    u8 downwards = (direction & PIRANHA_DOWN) >> 1;
    rotation.y = rotationsY[leftwards];
    s32 distanceX;
    s32 distanceY;
    StageActor::getClosestPlayerFunction(position.x >> 12, position.y >> 12, &distanceX, &distanceY);
    bool isFar = distanceX <= -PLAYER_FAR || distanceX >= PLAYER_FAR;
    velocity.x = piranhaVelocitiesX[isFar];
    velocity.y = piranhaVelocitiesY[isFar];
    if (leftwards)
        velocity.x = -velocity.x;
    if (downwards)
        velocity.y = -velocity.y;
    velocity.z = 0;
    accelY = 0;
    targetVelocityY = 0;
    switchState(&Fireball::piranhaPlantState, NULL);
}

bool Fireball::updatePlayerCollider()
{
    Player& owner = *Game::getPlayer(ownerType);
    Stage::anonymousActor->velocity.x = velocity.x;         // for the callback, like the player's number
    Stage::anonymousActor->linkPlayer(ownerType);
    activeCollider.clearCollision();
    activeCollider.processAnonymous(position, playerAcConfig, owner.activeCollider.layerID);
    if (activeCollider.collidedGroups & (AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_CHASER)
            | AC_BIT(GROUP_BULLET) | AC_BIT(GROUP_DEBRIS))) {
        if (activeCollider.collisionFlags & ActiveCollider::ATTACK_FAILED)
            SND::playSFX(SFX_FIREBALL_HIT, &position);
        return true;
    }
    return false;
}

void Fireball::playerActiveCallback(ActiveCollider& self, ActiveCollider& other)
{
    if (!(other.config.detectAttacks & AC_BIT(ATTACK_FIREBALL)))
        return;
    StageActor& fireball = *self.owner;
    StageActor& target = *other.owner;
    self.collisionState |= ActiveCollider::DONE;
    if (target.actorType == ACTOR_STAGE_ENTITY) {
        StageEntity& entity = (StageEntity&)target;
        if (entity.collisionType & COLLISION_FIREBALL)
            return;
        entity.collisionDirection = getDirectionOf(fireball.velocity.x);
        if (entity.updateStateID != StageEntity::UPDATE_CARRIED)
            entity.linkPlayer(fireball.linkedPlayerID);
        entity.collisionType |= COLLISION_FIREBALL;
    } else if (target.actorType == ACTOR_PLAYER) {
        s8 playerID = target.linkedPlayerID;
        if (StageEntity::isBelowCamera(fireball.position.y, self, playerID))
            return;
        if (playerID == fireball.linkedPlayerID) {
            self.collidedGroups &= ~AC_BIT(GROUP_PLAYER);
            return;
        }
        Player& player = *Game::getPlayer(playerID);
        if (player.isUnhurtable()) {
            self.collidedGroups &= ~AC_BIT(GROUP_PLAYER);
            return;
        }
        if (player.isMini()) {
            hurtByNobody(player);
            return;
        }
        if (player.subActionFlag & Player::SUB_ACTION_BUMPED || player.isMega()
                || Game::playerStarmanTimer[player.linkedPlayerID] != 0 || player.actionFlag & Player::ACTION_IN_SHELL)
            return;
        player.doBump(Vec2(StageEntity::unitDirection[getDirectionOf(fireball.velocity.x)] * FX32(1.375), 0));
    }
}

void Fireball::applyBounceEnemy(u32 steepness, bool uphill)
{
    bool downhill = direction == uphill;
    velocity.x = StageEntity::unitDirection[direction] * enemyBounceVelocitiesX[steepness][downhill];
    velocity.y = enemyBounceVelocitiesY[steepness][downhill];
    velocity.z = 0;
}

void Fireball::applyBouncePlayer(u32 steepness, bool uphill)
{
    bool downhill = direction == uphill;
    velocity.x = StageEntity::unitDirection[direction] * playerBounceVelocitiesX[steepness][downhill];
    velocity.y = playerBounceVelocitiesY[steepness][downhill];
    velocity.z = 0;
}

void Fireball::extinguish()
{
    Particle::Handler::createParticle(0xAC, position);
    Particle::Handler::createParticle(0xAD, position);
    destroy();
}

void Fireball::createPlayer()
{
    if (CollisionMgr::scanPointSolid(position.x, position.y)) {
        burst();
        return;
    }
    updateDrawPriority(position);
    rotation.y = rotationsY[direction];
    velocity.x = playerVelocitiesX[direction];
    velocity.y = FX32(-3);
    velocity.z = 0;
    accelY = FALL_ACCELERATION;
    targetVelocityY = FALL_SPEED;
    switchState(&Fireball::playerState, NULL);
}

bool Fireball::playerState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (isOut()) {
            destroy();
            return true;
        }
        CollisionMgr& collisionMgr = collisionManagers[id];
        PlatformMgr& platformMgr = platformManagers[id];
        VEC_Add(&position, &velocity, &position);
        updateVerticalVelocity();
        collisionMgr.clearCollision();
        platformManagers[id].setPlatform(NULL);
        collisionMgr.updateCombined(&position, &velocity, &ownerType, &bottomSensor, &topSensor, &sideSensor,
                                    &platformMgr, 0);
        updateDrawPriority(position);
        if (StageEntity::checkLiquidCollision(position, lastPosition, 1, true) == LIQUID_LAVA) {
            burst();
            return true;
        }
        if (collisionMgr.collisionResult & (CollisionMgr::WALL_ANY | CollisionMgr::CEILING_ANY)) {
            burst();
            return true;
        }
        if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
            if (collisionMgr.collisionResult & CollisionMgr::GROUND_PLATFORM
                    && platformManagers[id].getPlatformFlags(Platform::ONLY_PLAYERS)) {
                burst();
                return true;
            }
            if (collisionMgr.getBottomModifierType() != TILE_QUICKSAND) {
                u32 steepness = collisionMgr.getGroundSteepness();
                bool uphill = collisionMgr.isGroundUphillAbs();
                if (collisionMgr.getGroundAngleAbs(direction) >= TOO_STEEP) {
                    burst();
                    return true;
                }
                applyBouncePlayer(steepness, uphill);
            }
        }
        if (updatePlayerCollider()
                || (platformMgr.getPlatform() != NULL && platformMgr.getPlatform()->flags & Platform::BURSTS_FIREBALLS)) {
            if (!(activeCollider.collidedGroups & AC_BIT(GROUP_PLAYER))) {
                extinguish();
                return true;
            }
            Player& player = *activeCollider.getPlayer();
            if (!StageEntity::isBelowCamera(position.y, activeCollider, activeCollider.getPlayer()->linkedPlayerID)) {
                if (isFireproof(player))
                    SND::playSFX(SFX_FIREBALL_HIT, &position);
                extinguish();
                return true;
            }
        }
        trailTimer++;
        if (trailTimer > 2) {
            trailTimer = 0;
            Effects::spawn(Effects::EFFECT_FIREBALL_TRAIL, position, 0, 0, 0, drawFlags);
        }
    }
    return true;
}

bool Fireball::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

void Fireball::update()
{
    anim.update();
    if (!isSet(updateFunction))
        return;
    lastPosition = position;
    (this->*updateFunction)(NULL);
}

void Fireball::destroy()
{
    if (Fireballs::activeFireballs[ownerType] != 0)
        Fireballs::activeFireballs[ownerType]--;
    active = false;
    ownerType = 0;
    playerID = -1;
    updateFunction = NULL;
}

bool Fireball::create(s8 ownerType, const Vec3& position, u8 direction, const Vec3*, u8 id)
{
    active = true;
    this->ownerType = ownerType;
    this->position = position;
    lastPosition = position;
    this->direction = direction;
    viewID = StageView::getAt(this->position);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    anim.init(animations, ANIMATION_FLY, OAM::Anim::LOOP, FX32(1), 0);
    this->id = id;
    updateDrawPriority(this->position);
    Fireballs::activeFireballs[this->ownerType]++;
    if (this->ownerType == OWNER_PIRANHA_PLANT)
        createPiranhaPlant();
    else if (this->ownerType == OWNER_FIRE_BRO)
        createFireBro();
    else
        createPlayer();
    collisionManagers[this->id].reset();
    return true;
}

void Fireball::updateDrawPriority(const Vec3& position)
{
    drawFlags = CollisionMgr::getTileType(position.x, position.y) & 0x3000 ? OAM::PRIORITY_1 : OAM::PRIORITY_0;
}

void Fireball::updateVerticalVelocity()
{
    if (velocity.y < targetVelocityY) {
        fx32 speed = velocity.y - accelY;
        velocity.y = speed > targetVelocityY ? targetVelocityY : speed;
    } else if (velocity.y > targetVelocityY) {
        fx32 speed = velocity.y + accelY;
        velocity.y = speed < targetVelocityY ? targetVelocityY : speed;
    }
}

Fireball::~Fireball()
{
}

Fireball::Fireball()
{
    active = false;
    ownerType = 0;
    playerID = -1;
    updateFunction = NULL;
}

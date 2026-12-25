// ov042
#include "Actors/BobOmb.hpp"
#include "Actors/MontyTank.hpp"
#include "Actors/Timer.hpp"
#include "Game/Effect.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"

enum {
    FILE_ANIMATION = FS_EXT_FILE_ID(0x4D0, 0xC708),
    FILE_MODEL = FS_EXT_FILE_ID(0x4D1, 0xC709)
};

enum {
    SFX_EXPLOSION = 0x69,
    SFX_LANDING = 0x1BD
};

enum {
    FUSE_TIME = 240,
    BLINK_TIME = 60,                // before the end
    BLAST_TIME = 16
};

enum { PIECES_BRICK = 0, PIECES_QUESTION_BLOCK = 3 };

enum { NOBODY = 3 };

#define ANIMATION_SPEED FX32(0.5)
#define GRAVITY FX32(-0.1875)
#define FALL_SPEED FX32(-4)
#define STOMP_VELOCITY FX32(0.28125)
#define TURNING_HEIGHT FX32(6)      // it rolls around this point

const u8 BobOmb::tileShardTypes[4] = { 5, 2, 1, 6 };
const fx16 BobOmb::directionalWalkVelocities[2] = { FX16(0.5), FX16(-0.5) };
const fx16 BobOmb::directionalBumpedVelocities[2] = { FX16(2.5), FX16(-2.5) };
const s16 BobOmb::directionalTurnRotationSpeeds[2] = { 0x400, -0x400 };
const CollisionMgr::PointSensor BobOmb::topSensor(0, 0, FX32(16));
const CollisionMgr::PointSensor BobOmb::bottomSensor(0, 0, 0);
const CollisionMgr::PointSensor BobOmb::sideSensor(0, FX32(6), FX32(6));
const fx32 BobOmb::pipeOutVelocitiesX[4] = { 0, 0, FX32(-0.5), FX32(0.5) };
const fx32 BobOmb::pipeOutVelocitiesY[4] = { FX32(0.5), FX32(-0.5), 0, 0 };
const AcConfig BobOmb::acConfig = {
    { 0, FX32(8), FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0,
    damagePlayerCallback
};
const s16 BobOmb::blastGrid[2][BLAST_TILES] = {
    { -16, 0, 16, -16, 0, 16, -16, 0, 16 }, { -16, -16, -16, 0, 0, 0, 16, 16, 16 }
};

const ActorProfile BobOmb::profile = { construct, 0x23, 0x30, loadResources };

inline void BobOmb::setDirection(u8 newDirection)
{
    direction = newDirection;
    rotation.y = directionalRotationY[newDirection];
}

inline void BobOmb::leaveCarriedState()
{
    if (updateStateID == UPDATE_MAIN)
        return;
    if (updateStateID == UPDATE_DROPPED)
        thrownStop();
    else if (updateStateID == UPDATE_CARRIED)
        released();
    updateStateID = UPDATE_MAIN;
}

inline void BobOmb::linkCollider()
{
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
}

inline void BobOmb::updateSensors()
{
    updateBottomSensor();
    if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
        velocity.y = 0;
    updateTopSensor();
    updateSideSensors();
}

inline void BobOmb::bounceBack(u8 side)
{
    direction = side;
    if (side == getDirectionOf(velocity.x))
        return;
    velocity.x = -velocity.x;
    targetVelocity.x = -targetVelocity.x;
    SND::playSFX(SFX_SHELL_BOUNCE, &position);
}

inline bool BobOmb::touchPlayer(ActiveCollider& self, ActiveCollider& other, Player& player)
{
    if (isBelowCamera(position.y, self, player.linkedPlayerID))
        return false;
    if (playerCollisionCooldown[player.linkedPlayerID] != 0)
        return false;
    playerCollisionCooldown[player.linkedPlayerID] = 5;
    if (playerCollision(self, other)) {
        self.collisionState |= ActiveCollider::DONE;
        return false;
    }
    return !(other.collidedGroups & AC_BIT(GROUP_PLAYER_SPECIAL));
}

inline void BobOmb::scoreFor(StageEntity& target, s32 combo, s32 comboEnhanced, s32 scorer) const
{
    if (target.scoreType == SCORE_REGULAR)
        target.getScorePointsRegular(combo, 0, FX32(24), scorer);
    else if (target.scoreType == SCORE_ENHANCED)
        target.getScorePointsEnhanced(comboEnhanced, 0, FX32(24), scorer);
}

// An attack that did nothing: it bounces off.
static inline bool isWall(const ActiveCollider& self, const ActiveCollider& other)
{
    return self.collisionFlags & ActiveCollider::ATTACK_FAILED && !(other.config.options & AC_NO_BOUNCE)
        && other.config.attack == ATTACK_NONE;
}

BobOmb* BobOmb::spawnFromMontyTank(const Vec3& position, bool primed)
{
    return static_cast<BobOmb*>(spawnActor(0x23, primed ? SETTING_PRIMED : SETTING_HELD, &position, NULL, NULL, NULL));
}

void BobOmb::explode()
{
    leaveCarriedState();
    switchState(&BobOmb::explodeState, NULL);
}

void BobOmb::groundPoundedActiveCallback(ActiveCollider& self, ActiveCollider& other)
{
    BobOmb& bobOmb = static_cast<BobOmb&>(*self.owner);
    StageActor& actor = *other.owner;
    u8 side = bobOmb.isBehindTarget(actor);
    bobOmb.collisionSelfPos = self.intersectionCenter;
    bobOmb.collisionActorPos = other.intersectionCenter;

    if (actor.actorType == ACTOR_STAGE_ENTITY) {
        StageEntity& target = static_cast<StageEntity&>(actor);
        if (!(other.config.detectAttacks & AC_BIT(ATTACK_ENTITY))) {
            if (isWall(self, other))
                bobOmb.bounceBack(side);
            return;
        }
        if (bobOmb.scoreCombo < target.scoreCombo)
            return;
        if (self.collidedAttacks & AC_ALL_ATTACKS) {
            bobOmb.collisionDirection = side;
            bobOmb.collisionType |= COLLISION_ENTITY;
        }
        target.collisionDirection = side ^ 1;
        target.linkPlayer(bobOmb.linkedPlayerID);
        target.collisionType |= COLLISION_ENTITY;
        self.collisionState |= ActiveCollider::DONE;
        if (target.scoreType == SCORE_NONE)
            return;
        u8 combo = bobOmb.scoreCombo;
        if (combo < 8)
            combo++;
        bobOmb.scoreCombo = combo;
        bobOmb.scoreFor(target, combo, combo, bobOmb.linkedPlayerID);
        bobOmb.playHitSFX(combo);
        return;
    }
    if (actor.actorType != ACTOR_PLAYER)
        return;
    Player& player = static_cast<Player&>(actor);
    if (bobOmb.touchPlayer(self, other, player))
        bobOmb.damagePlayer(self, player);
}

void BobOmb::weaponActiveCallback(ActiveCollider& self, ActiveCollider& other)
{
    BobOmb& bobOmb = static_cast<BobOmb&>(*self.owner);
    StageActor& actor = *other.owner;
    u8 side = bobOmb.isBehindTarget(actor);
    bobOmb.collisionSelfPos = self.intersectionCenter;
    bobOmb.collisionActorPos = other.intersectionCenter;

    if (actor.actorType == ACTOR_STAGE_ENTITY) {
        StageEntity& target = static_cast<StageEntity&>(actor);
        if (!(other.config.detectAttacks & AC_BIT(ATTACK_ENTITY))) {
            if (isWall(self, other))
                bobOmb.bounceBack(side);
            return;
        }
        if (bobOmb.primedSpawn && target.id == MONTY_TANK) {
            bobOmb.explode();
            return;
        }
        target.collisionDirection = side ^ 1;
        target.linkPlayer(bobOmb.playerID);
        target.collisionType |= COLLISION_ENTITY;
        if (target.scoreType != SCORE_NONE) {
            bobOmb.scoreFor(target, 1, 4, bobOmb.playerID);
            SND::playSFX(SFX_HIT, &bobOmb.position);
        }
        self.collisionState |= ActiveCollider::DONE;
        return;
    }
    if (actor.actorType != ACTOR_PLAYER)
        return;
    Player& player = static_cast<Player&>(actor);
    if (!bobOmb.touchPlayer(self, other, player))
        return;
    if (player.getShellState() == SHELL_IDLE && side != getDirectionOf(bobOmb.velocity.x)) {
        bobOmb.velocity.x = -bobOmb.velocity.x;
        bobOmb.targetVelocity.x = -bobOmb.targetVelocity.x;
        bobOmb.direction = side;
    }
    bobOmb.damagePlayer(self, player);
}

void BobOmb::explodeCallback(ActiveCollider& self, ActiveCollider& other)
{
    BobOmb& bobOmb = static_cast<BobOmb&>(*self.owner);
    StageActor& actor = *other.owner;
    u8 side = bobOmb.isBehindTarget(actor);
    bobOmb.collisionSelfPos = self.intersectionCenter;
    bobOmb.collisionActorPos = other.intersectionCenter;

    if (actor.actorType == ACTOR_STAGE_ENTITY) {
        StageEntity& target = static_cast<StageEntity&>(actor);
        if (!(other.config.detectAttacks & AC_BIT(ATTACK_ENTITY)))
            return;
        if (bobOmb.scoreCombo < target.scoreCombo)
            return;
        target.collisionDirection = side ^ 1;
        target.linkPlayer(bobOmb.playerID);
        target.collisionType |= COLLISION_ENTITY;
        self.collisionState |= ActiveCollider::DONE;
        if (target.scoreType == SCORE_NONE)
            return;
        u8 combo = bobOmb.scoreCombo;
        if (combo < 8)
            combo++;
        bobOmb.scoreCombo = combo;
        if (bobOmb.playerID != -1)
            bobOmb.scoreFor(target, combo, combo, bobOmb.playerID);
        target.playHitSFX(combo);
        return;
    }
    if (actor.actorType != ACTOR_PLAYER)
        return;
    Player& player = static_cast<Player&>(actor);
    if (isBelowCamera(bobOmb.position.y, self, player.linkedPlayerID))
        return;
    player.dealDamage(bobOmb, 0, FX32(4), DAMAGE_HIT);
}

void BobOmb::onGroundPound()
{
    direction = collisionDirection;
    playerID = linkedPlayerID;
    updateStep = 0;
    switchState(&BobOmb::groundPoundedState, NULL);
}

void BobOmb::onFireballHit()
{
    playerID = linkedPlayerID;
    setDirection(collisionDirection);
    velocity.x = unitDirection[direction] * FX32(0.5);
    velocity.y = FX32(1.5);
    targetVelocity.x = 0;
    switchState(&BobOmb::tickingState, NULL);
}

void BobOmb::updateAnimation()
{
    model.update();
}

s32 BobOmb::onDestroy()
{
    return true;
}

void BobOmb::onCleanupResources()
{
}

void BobOmb::onBlockHit()
{
    if (isInState(&BobOmb::explodeState))
        return;
    leaveCarriedState();
    SND::playSFX(SFX_HIT, &position);
    direction = blockHitDirection;
    velocity.x = directionalDefeatedHVelocity[direction];
    velocity.y = FX32(3);
    velocity.z = 0;
    updateStep = 0;
    switchState(&BobOmb::tickingState, NULL);
}

s32 BobOmb::onRender()
{
    if (attachToMontyTank) {
        const MontyTank* tank = static_cast<MontyTank*>(ProcessManager::getObjectByID(montyTankGUID));
        if (tank != NULL) {
            position = tank->moleHeadPosition;
            rotation = tank->moleRotation;
        }
    }
    Vec3 place(position);
    Vec3s angle(rotation);
    if (isInState(&BobOmb::explodeState))
        return true;
    wrapPosition(place, &angle, true);
    applyFireballWiggle();
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angle.y);
    MTX::translate(Game::modelMatrix, 0, TURNING_HEIGHT, 0);
    MTX::rotateX(Game::modelMatrix, angle.x);
    MTX::translate(Game::modelMatrix, 0, -TURNING_HEIGHT, 0);
    if (fuseTimer != 0 && fuseTimer < BLINK_TIME && Game::actorTimer & 2) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, true);
        model.drawAt(Game::modelMatrix, &wiggleScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, false);
    } else {
        model.drawAt(Game::modelMatrix, &wiggleScale);
    }
    return true;
}

bool BobOmb::updateMain()
{
    updateState(NULL);
    if (checkCrushed())
        switchState(&BobOmb::explodeState, NULL);
    if (!isInState(&BobOmb::montyTankHeldState))
        destroyInactive(0);
    return true;
}

void BobOmb::entityCollision(ActiveCollider& self, StageActor& actor)
{
    if (primedSpawn && actor.id == MONTY_TANK && (updateStateID != UPDATE_MAIN || isInState(&BobOmb::bumpedState))) {
        explode();
        return;
    }
    if (!isInState(&BobOmb::walkState))
        return;
    fx32 distance = self.intersectionDistX[GROUP_ENTITY];
    if ((direction == LEFT && distance > 0) || (direction == RIGHT && distance < 0))
        switchState(&BobOmb::turnState, NULL);
}

void BobOmb::damagePlayer(ActiveCollider& self, Player& player)
{
    if (attachToMontyTank)
        return;
    u8 side = getDirectionOf(self.intersectionDistX[GROUP_PLAYER]);
    if (isInState(&BobOmb::tickingState) || isInState(&BobOmb::groundPoundedState) || isInState(&BobOmb::bumpedState)) {
        if (tryGrab(player))
            return;
        direction = side;
        setBumped();
        playerID = player.linkedPlayerID;
        updateStep = 0;
        switchState(&BobOmb::bumpedState, NULL);
        return;
    }
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_VELOCITY, true, false);
    if (stomp != STOMP_NONE) {
        if (stomp != STOMP_NORMAL)
            return;
        if (isInState(&BobOmb::pipeOutState)) {
            fx32 backwards = unitDirection[direction ^ 1];
            collisionMgr.updateSideSensors(&backwards, (CollisionMgr::SensorFlags)0);
        }
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        playerID = player.linkedPlayerID;
        switchState(&BobOmb::tickingState, NULL);
        return;
    }
    if (player.getShellState() == SHELL_IDLE) {
        if ((side == RIGHT && player.velH > 0) || (side != RIGHT && player.velH < 0))
            player.velH = 0;
        if (direction != side && isInState(&BobOmb::walkState))
            switchState(&BobOmb::turnState, NULL);
        return;
    }
    player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

s32 BobOmb::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    primedLanded = false;
    montyTankGUID = 0;
    carryWeight = CARRY_LIGHT;
    releaseMode = RELEASE_DROP;
    fuseTimer = FUSE_TIME;
    targetVelocity.x = 0;
    targetVelocity.y = FALL_SPEED;
    targetVelocity.z = 0;
    properties = PROPERTY_1;
    activeSize.x = 16;
    activeSize.y = 16;
    viewOffset.x = 0;
    viewOffset.y = 8;
    renderSize.x = 16;
    renderSize.y = 16;
    centerOffset.x = 0;
    centerOffset.y = FX32(8);
    centerOffset.z = 0;
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    collisionMgr.lastPosition.x = position.x;
    primedSpawnCooldown = 0;
    if (settings & SETTING_HELD) {
        primedSpawn = true;
        switchState(&BobOmb::montyTankHeldState, NULL);
    } else if (settings & SETTING_FROM_PIPE) {
        switchState(&BobOmb::pipeOutState, NULL);
    } else if (settings & SETTING_PRIMED) {
        primedSpawn = true;
        primedSpawnCooldown = 5;
        linkCollider();
        switchState(&BobOmb::tickingState, NULL);
    } else {
        setDirection(getHorizontalDirectionToPlayer(position));
        linkCollider();
        switchState(&BobOmb::walkState, NULL);
    }
    return true;
}

void BobOmb::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    activeCollider.unlink();
    StageEntity::defeat(velocityX, velocityY, accelY, arg);
}

bool BobOmb::pipeOutState(void* arg)
{
    if (updateStep == 0) {
        u8 pipe = settings & SETTING_PIPE_DIRECTION;
        model.init(ANIMATION_WALK, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        linkCollider();
        if (pipe & PIPE_SIDEWAYS)
            direction = (pipe & 1) ^ 1;
        else
            direction = getHorizontalDirectionToPlayer(position);
        rotation.y = directionalRotationY[direction];
        velocity.x = pipeOutVelocitiesX[pipe];
        velocity.y = pipeOutVelocitiesY[pipe];
        velocity.z = 0;
        cooldownA = 32;
        activeCollider.config.detectGroups &= ~AC_BIT(GROUP_ENTITY);
        updateStep++;
    } else if (updateStep == -1) {
        activeCollider.config.detectGroups |= AC_BIT(GROUP_ENTITY);
        position.z = FX32(128);
    } else {
        if (cooldownA == 0) {
            switchState(&BobOmb::walkState, NULL);
            return true;
        }
        applyVelocity();
        model.update();
    }
    return true;
}

bool BobOmb::montyTankHeldState(void* arg)
{
    if (updateStep == 0) {
        model.init(ANIMATION_TICK, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        updateStep++;
    } else if (updateStep == -1) {
        linkCollider();
        rotation.y = directionalRotationY[direction];
    } else {
        if (!attachToMontyTank) {
            playerID = 0;
            switchState(&BobOmb::tickingState, NULL);
            return true;
        }
        model.update();
    }
    return true;
}

bool BobOmb::explodeState(void* arg)
{
    if (updateStep == 0) {
        Particle::Handler::createParticle(0x13, position);
        Particle::Handler::createParticle(0x14, position);
        Particle::Handler::createParticle(0x15, position);
        Particle::Handler::createParticle(0x16, position);
        Particle::Handler::createParticle(0x17, position);
        Particle::Handler::createParticle(0x18, position);
        Particle::Handler::createParticle(0x19, position);
        SND::playSFX(SFX_EXPLOSION, &position);
        if (primedSpawn)
            ViewShaker::start(4, viewID);
        explodeFrame = 0;
        explodeDelay = 1;
        activeCollider.config.detectGroups = 0;
        activeCollider.config.callback = NULL;
        rotation.y = directionalRotationY[direction];
        position.y += FX32(8);
        updateStep++;
    } else if (updateStep != -1) {
        if (explodeDelay != 0) {
            explodeDelay--;
            if (explodeDelay != 0)
                return true;
            activeCollider.config.attack = ATTACK_ENTITY;
            activeCollider.config.detectGroups |= AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_CHASER)
                | AC_BIT(GROUP_FIREBALL) | AC_BIT(GROUP_BULLET);
            activeCollider.config.detectAttacks = 0;
            activeCollider.config.rect.x = 0;
            activeCollider.config.rect.y = 0;
            activeCollider.config.rect.halfWidth = FX32(18);
            activeCollider.config.rect.halfHeight = FX32(18);
            activeCollider.config.callback = explodeCallback;
        }
        if (explodeFrame < BLAST_TILES) {
            // Two tiles side by side a frame: most of them twice, and one column more on the right.
            u16 y = blastGrid[1][explodeFrame] + TILE_CORNER(-position.y >> 12) + 8;
            u16 x = blastGrid[0][explodeFrame] + TILE_CORNER(position.x >> 12) + 8;
            for (s32 i = 0; i < 2; i++) {
                u32 tile = Stage::stageLayout->getTileBehavior(x, y, Game::localPlayerID);
                if (tile & (TILE_QUESTION_BLOCK | TILE_BREAKABLE | TILE_BRICK)) {
                    Stage::stageLayout->changeTile(x, y, StageLayout::REPLACE_WITH_NOTHING);
                    Vec3 place(x << 12, -y << 12, FX32(512));
                    u32 pieces;
                    if (tile & TILE_QUESTION_BLOCK)
                        pieces = PIECES_QUESTION_BLOCK;
                    else if (tile & TILE_BRICK)
                        pieces = PIECES_BRICK;
                    else
                        pieces = tileShardTypes[TILE_BREAKABLE + 3 - tile];
                    Effects::spawn(Effects::EFFECT_BLOCK_PIECES, place, 0, 0, NOBODY, pieces << 8 | 2);
                    SND::playSFX(SFX_BLOCK_PIECES, &place);
                }
                x += 16;
            }
        }
        explodeFrame++;
        if (explodeFrame < BLAST_TIME)
            return true;
        destroy(true);
    }
    return true;
}

bool BobOmb::bumpedState(void* arg)
{
    if (updateStep == 0) {
        SND::playSFX(SFX_HIT, &position);
        scoreCombo = 0;
        activeCollider.config.callback = weaponActiveCallback;
        accelV = GRAVITY;
        updateStep++;
    } else if (updateStep == -1) {
        scoreCombo = 0;
        activeCollider.config.detectGroups &= ~(AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_BULLET));
        activeCollider.config.callback = damagePlayerCallback;
    } else {
        updateVerticalVelocity();
        applyMovement();
        CollisionMgr::Result ground = updateBottomSensor();
        updateBounce(FX32(0.1875), FX32(0.5), FX32(0.5));
        collisionMgr.updateTopSensor(ground);
        updateSideSensors();
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            setDirection(direction ^ 1);
            velocity.x = -velocity.x;
        }
        if (velocity.x == 0) {
            switchState(&BobOmb::tickingState, NULL);
            return true;
        }
        if (tickFuse()) {
            switchState(&BobOmb::explodeState, NULL);
            return true;
        }
    }
    return true;
}

void BobOmb::setBumped()
{
    rotation.y = directionalRotationY[direction];
    velocity.x = directionalBumpedVelocities[direction];
    velocity.y = FX32(2);
    velocity.z = 0;
}

bool BobOmb::updateDropped()
{
    if (tickFuse()) {
        playerID = linkedPlayerID;
        thrownStop();
        updateStateID = UPDATE_MAIN;
        switchState(&BobOmb::explodeState, NULL);
        return true;
    }
    return StageEntity::updateDropped();
}

bool BobOmb::updateCarried()
{
    if (tickFuse()) {
        direction = Game::getPlayer(linkedPlayerID)->direction;
        if (updateCarriedCollision()) {
            activeCollider.unlink();
            SND::playSFX(SFX_HIT, &position);
            getScorePointsRegular(1, 0, FX32(24), linkedPlayerID);
            defeat(0, FX32(3), GRAVITY, 0);
            return true;
        }
        playerID = linkedPlayerID;
        released();
        updateStateID = UPDATE_MAIN;
        switchState(&BobOmb::explodeState, NULL);
        return true;
    }
    return StageEntity::updateCarried();
}

void BobOmb::thrownStop()
{
    StageEntity::thrownStop();
    playerID = linkedPlayerID;
}

void BobOmb::thrown()
{
    StageEntity::thrown();
    activeCollider.config.attack = ATTACK_NONE;
    activeCollider.config.callback = weaponActiveCallback;
}

void BobOmb::released()
{
    StageEntity::released();
    rotation.y = directionalRotationY[direction];
    model.init(ANIMATION_TICK, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
}

void BobOmb::grabbed()
{
    model.init(ANIMATION_STAND, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
    startAttack(AC_BIT(GROUP_BULLET), entityAsWeaponActiveCallback);
}

bool BobOmb::groundPoundedState(void* arg)
{
    if (updateStep == 0) {
        model.init(ANIMATION_TICK, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        scoreCombo = 0;
        accelH = FX32(0.0625);
        velocity.x = groundPoundedSpeed[direction];
        targetVelocity.x = 0;
        rotation.y = directionalRotationY[direction];
        playerCollisionCooldown[linkedPlayerID] = 10;
        activeCollider.config.attack = ATTACK_ENTITY;
        activeCollider.config.callback = groundPoundedActiveCallback;
        SND::playSFX(SFX_HIT, &position);
        updateStep++;
    } else if (updateStep == -1) {
        scoreCombo = 0;
        accelH = 0;
        targetVelocity.x = 0;
        activeCollider.config.attack = ATTACK_NONE;
        activeCollider.config.callback = damagePlayerCallback;
    } else {
        updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        CollisionMgr::Result ground = updateBottomSensor();
        if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
            updateBounce(FX32(0.1875), accelH != 0 ? FX32(1) : FX32(0.5), FX32(0.5));
        collisionMgr.updateTopSensor(ground);
        updateSideSensors();
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            setDirection(direction ^ 1);
            velocity.x = -velocity.x >> 1;
        }
        if (tickFuse()) {
            switchState(&BobOmb::explodeState, NULL);
            return true;
        }
        if (velocity.x == 0) {
            switchState(&BobOmb::tickingState, NULL);
            return true;
        }
        model.update();
    }
    return true;
}

bool BobOmb::tickingState(void* arg)
{
    if (updateStep == 0) {
        rotation.y = directionalRotationY[direction];
        model.init(ANIMATION_TICK, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (primedSpawn && !primedLanded)
            position.x += Stage::cameraSpeed[0].x;
        if (primedSpawnCooldown != 0) {
            primedSpawnCooldown--;
        } else {
            updateBottomSensor();
            if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
                primedLanded = true;
                updateBounce(FX32(0.1875), FX32(0.5), FX32(0.5));
                if (primedSpawn && velocity.y != 0)
                    SND::playSFX(SFX_LANDING, &position);
            }
            updateTopSensor();
            updateSideSensors();
        }
        if (tickFuse()) {
            switchState(&BobOmb::explodeState, NULL);
            return true;
        }
        model.update();
    }
    return true;
}

bool BobOmb::tickFuse()
{
    fuseTimer--;
    return fuseTimer == 0;
}

bool BobOmb::turnState(void* arg)
{
    if (updateStep == 0) {
        model.init(ANIMATION_WALK, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        velocity.x = 0;
        velocity.z = 0;
        direction ^= 1;
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateSensors();
        if (rotation.y == directionalRotationY[direction]) {
            switchState(lastUpdateFunction, NULL);
            return true;
        }
        rotation.y += directionalTurnRotationSpeeds[direction];
        model.update();
    }
    return true;
}

bool BobOmb::walkState(void* arg)
{
    if (updateStep == 0) {
        model.init(ANIMATION_WALK, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        velocity.x = directionalWalkVelocities[direction];
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateSensors();
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            switchState(&BobOmb::turnState, NULL);
            return true;
        }
        model.update();
    }
    return true;
}

void BobOmb::updateState(void* arg)
{
    (this->*updateFunction)(arg);
}

bool BobOmb::switchState(StateFunction function, void* arg)
{
    if (updateFunction != function) {
        if (isSet(updateFunction)) {
            updateStep = -1;
            (this->*updateFunction)(arg);
        }
        lastUpdateFunction = updateFunction;
        updateFunction = function;
        updateStep = 0;
        (this->*updateFunction)(arg);
    }
    return true;
}

bool BobOmb::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool BobOmb::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* BobOmb::construct()
{
    return new BobOmb;
}

// ov068
#include "Actors/BuzzyBeetle.hpp"
#include "Actors/GroundPound.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

enum {
    FILE_ANIMATION = 0x58F,
    FILE_MODEL = 0x590,
    FILE_SHELL_MODEL = 0x591
};

enum { SFX_BEETLE_STOMP = 0x6F };

#define STOMP_VELOCITY FX32(0.28125)
#define GRAVITY FX32(-0.1875)
#define FALL_SPEED FX32(-4)
#define ANIMATION_SPEED FX32(1.75)
#define MIDDLE_Y FX32(6)

// What a rolling shell does to tiles.
#define TILE_FLAGS_BLOCKS (CollisionMgr::SENSOR_QUESTION_BLOCKS | CollisionMgr::SENSOR_BRICKS)
#define TILE_FLAGS_COINS (CollisionMgr::SENSOR_COINS | CollisionMgr::SENSOR_COIN_OUTLINES)

const s16 BuzzyBeetle::shellExitRotationsX[2] = { 0xA00, -0xA00 };
const s16 BuzzyBeetle::ceilingRotationsY[2] = { -0x6000, 0x6000 };
const fx16 BuzzyBeetle::droppedVelocitiesX[2] = { FX32(1.5), FX32(-1.5) };
const fx16 BuzzyBeetle::velocitiesX[2] = { FX32(0.5), FX32(-0.5) };
const CollisionMgr::PointSensor BuzzyBeetle::defaultTopSensor(CollisionMgr::SENSOR_POINT, 0, FX32(12));
const CollisionMgr::PointSensor BuzzyBeetle::defaultBottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor BuzzyBeetle::defaultSideSensor(CollisionMgr::SENSOR_POINT, FX32(6), FX32(6));
const CollisionMgr::LineSensorH BuzzyBeetle::droppedBottomSensor(CollisionMgr::SENSOR_LINE, FX32(-3), FX32(2), 0);
const AcConfig BuzzyBeetle::defaultAcConfig = {
    { 0, FX32(7.5), FX32(8), FX32(7.5) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS & ~AC_BIT(ATTACK_FIREBALL), 0,
    damagePlayerCallback
};

const ActorProfile BuzzyBeetle::profile = { construct, 0x36, 0x44, loadResources };

inline void BuzzyBeetle::enableTileInteraction()
{
    topSensor.flags |= TILE_FLAGS_COINS | TILE_FLAGS_BLOCKS;
    bottomSensor.flags |= TILE_FLAGS_COINS;
    sideSensor.flags |= TILE_FLAGS_COINS | TILE_FLAGS_BLOCKS;
}

inline void BuzzyBeetle::disableTileInteraction()
{
    topSensor.flags &= ~(TILE_FLAGS_COINS | TILE_FLAGS_BLOCKS);
    bottomSensor.flags &= ~TILE_FLAGS_COINS;
    sideSensor.flags &= ~(TILE_FLAGS_COINS | TILE_FLAGS_BLOCKS);
}

inline void BuzzyBeetle::layShell()
{
    properties |= PROPERTY_1;
    rotation.x = upsideDown ? -0x8000 : 0;
}

inline void BuzzyBeetle::leaveShell()
{
    direction = getHorizontalDirectionToPlayer(position);
    upsideDown = false;
    rotation.x = 0;
    switchState(&BuzzyBeetle::walkState, false);
}

inline void BuzzyBeetle::updateSensors()
{
    updateBottomSensor();
    updateTopSensor();
    updateSideSensors();
}

void BuzzyBeetle::onGroundPound()
{
    Player& player = *Game::getPlayer(linkedPlayerID);
    bool away = isBehindTarget(player);
    Vec3 middle((collisionSelfPos.x + collisionActorPos.x) >> 1, (collisionSelfPos.y + collisionActorPos.y) >> 1, FX32(512));
    Particle::Handler::createParticle(0xB6, middle);
    Particle::Handler::createParticle(0xB7, middle);
    Particle::Handler::createParticle(0xB8, middle);
    Particle::Handler::createParticle(0xB9, middle);
    switchState(&BuzzyBeetle::inShellState, false);
    kickedFaster = true;
    shellStarted(player);
    targetVelocity.x = groundPoundedSpeed[away];
    velocity.x = targetVelocity.x;
}

void BuzzyBeetle::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    StageEntity::defeat(velocityX, velocityY, accelY, arg);
    stateID = STATE_IN_SHELL;
}

void BuzzyBeetle::updateAnimation()
{
    if (updateStateID == UPDATE_DROPPED || updateStateID == UPDATE_ROLLING)
        rotation.y += rollingRotationYVelocity[direction];
}

void BuzzyBeetle::onBlockHit()
{
    SND::playSFX(SFX_HIT, &position);
    if (updateStateID != UPDATE_MAIN) {
        if (updateStateID == UPDATE_ROLLING)
            shellStopped();
        else if (updateStateID == UPDATE_DROPPED)
            thrownStop();
        else if (updateStateID == UPDATE_CARRIED)
            released();
        updateStateID = UPDATE_MAIN;
    }
    upsideDown = true;
    direction = blockHitDirection;
    velocity.x = directionalDefeatedHVelocity[direction] >> 1;
    velocity.y = FX32(3.5);
    velocity.z = 0;
    switchState(&BuzzyBeetle::inShellState, true);
}

s32 BuzzyBeetle::onDestroy()
{
    for (s32 i = 0; i < Game::getPlayerCount(); i++) {
        Player* player = Game::getPlayer(i);
        if (player != NULL && player->linkedActor == this)
            player->removeLinkedActor(*this);
    }
    return true;
}

void BuzzyBeetle::onCleanupResources()
{
}

s32 BuzzyBeetle::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angle.y);
    MTX::translate(Game::modelMatrix, 0, MIDDLE_Y, 0);
    MTX::rotateX(Game::modelMatrix, angle.x);
    MTX::translate(Game::modelMatrix, 0, -MIDDLE_Y, 0);
    MTX::rotateZ(Game::modelMatrix, angle.z);
    applyFireballWiggle();
    if (stateID == STATE_IN_SHELL)
        shellModel.drawAt(Game::modelMatrix, &wiggleScale);
    else
        model.drawAt(Game::modelMatrix, &wiggleScale);
    return true;
}

void BuzzyBeetle::entityCollision(ActiveCollider& self, StageActor& actor)
{
    fx32 distance = activeCollider.intersectionDistX[GROUP_ENTITY];
    if (!isInState(&BuzzyBeetle::walkState) && !isInState(&BuzzyBeetle::ceilingState))
        return;
    if ((direction == LEFT && distance > 0) || (direction == RIGHT && distance < 0))
        switchState(&BuzzyBeetle::turnState, false);
}

bool BuzzyBeetle::checkDamaged(Player& player)
{
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return false;
    // It turns to the player, on the ceiling away from it.
    u8 toPlayer = isInFrontOfTarget(player);
    if ((!(stateID & STATE_CEILING) && direction != toPlayer) || (stateID & STATE_CEILING && direction == toPlayer)) {
        direction ^= 1;
        if (!(stateID & STATE_CEILING))
            rotation.y = directionalRotationY[direction];
        if (stateID & STATE_CEILING)
            rotation.y = ceilingRotationsY[direction];
        velocity.x = -velocity.x;
        targetVelocity.x = -targetVelocity.x;
    }
    return true;
}

void BuzzyBeetle::damagePlayer(ActiveCollider& self, Player& player)
{
    u8 toPlayer = getDirectionOf(activeCollider.intersectionDistX[GROUP_PLAYER]) ^ 1;
    if (isInState(&BuzzyBeetle::walkState) || isInState(&BuzzyBeetle::turnState) || isInState(&BuzzyBeetle::ceilingState)) {
        PlayerStompType stomp = updatePlayerStomp(self, STOMP_VELOCITY, true, false);
        if (stomp != STOMP_NONE) {
            if (stomp == STOMP_NORMAL) {
                velocity.y = 0;
                switchState(&BuzzyBeetle::inShellState, false);
            }
            return;
        }
        if (player.getShellState() == SHELL_IDLE) {
            // The shell is solid: the player stops, and it turns around.
            if ((toPlayer == LEFT && player.velH > 0) || (toPlayer == RIGHT && player.velH < 0))
                player.velH = 0;
            if (direction == toPlayer && isInState(&BuzzyBeetle::walkState))
                switchState(&BuzzyBeetle::turnState, false);
            return;
        }
        checkDamaged(player);
    } else if (isInState(&BuzzyBeetle::inShellState)) {
        if (!tryGrab(player))
            StageEntity::shellStarted(player);
    }
}

bool BuzzyBeetle::updateMain()
{
    updateState(false);
    updateLiquids(GRAVITY);
    if (isInState(&BuzzyBeetle::ceilingState))
        targetVelV = FX32(4);
    destroyInactive(0);
    return true;
}

s32 BuzzyBeetle::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    carryWeight = CARRY_LIGHT;
    releaseMode = RELEASE_DROP;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    direction = getHorizontalDirectionToPlayer(position);
    centerOffset.x = 0;
    centerOffset.y = FX32(8);
    centerOffset.z = 0;
    stompSFX = SFX_BEETLE_STOMP;
    stateID = settings & SETTING_STATE;
    if (!(stateID & STATE_CEILING))
        rotation.y = directionalRotationY[direction];
    if (stateID & STATE_CEILING) {
        upsideDown = true;
        rotation.x = -0x8000;
        rotation.y = ceilingRotationsY[direction];
    }
    topSensor = defaultTopSensor;
    bottomSensor = defaultBottomSensor;
    sideSensor = defaultSideSensor;
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    collisionMgr.lastPosition.x = position.x;
    acConfig = defaultAcConfig;
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    if (stateID & STATE_IN_SHELL) {
        stateID = STATE_IN_SHELL;
        velocity.y = 0;
        switchState(&BuzzyBeetle::inShellState, false);
    } else if (stateID == STATE_WALK) {
        switchState(&BuzzyBeetle::walkState, false);
    } else {
        position.y += FX32(4);
        switchState(&BuzzyBeetle::ceilingState, false);
    }
    return true;
}

bool BuzzyBeetle::onPrepareResources()
{
    void* file = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(file, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    if (!shellModel.create(FS::Cache::getFile(FILE_SHELL_MODEL), 0, 0))
        return false;
    return true;
}

bool BuzzyBeetle::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_SHELL_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

bool BuzzyBeetle::turnState(u32 again)
{
    if (updateStep == 0) {
        model.init(0, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        direction ^= 1;
        velocity.x = 0;
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateSensors();
        s16 target;
        if (stateID == STATE_WALK) {
            if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
                velocity.y = 0;
            target = directionalRotationY[direction];
        } else {
            if (collisionMgr.collisionResult & CollisionMgr::CEILING_ANY)
                velocity.y = 0;
            target = ceilingRotationsY[direction];
        }
        rotation.y += directionalRotationYVelocity[direction];
        if (rotation.y == target) {
            switchState(lastUpdateFunction, false);
            return true;
        }
        model.update();
    }
    return true;
}

bool BuzzyBeetle::inShellState(u32 again)
{
    if (updateStep == 0) {
        stateID = STATE_IN_SHELL;
        properties &= ~PROPERTY_1;
        timer = SHELL_TIME;
        accelV = GRAVITY;
        targetVelocity.y = FALL_SPEED;
        scoreCombo = 0;
        updateStep++;
    } else if (updateStep == -1) {
        properties |= PROPERTY_1;
    } else {
        updateVerticalVelocity();
        applyMovement();
        updateSensors();
        if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
            updateBounce(FX32(0.1875), FX32(0.5), FX32(0.5));
        if (collisionMgr.collisionResult & CollisionMgr::CEILING_ANY)
            velocity.y = 0;
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            direction ^= 1;
            velocity.x = -velocity.x;
            targetVelocity.x = -targetVelocity.x;
        }
        if (updateBeginShellExit())
            leaveShell();
    }
    return true;
}

bool BuzzyBeetle::updateBeginShellExit()
{
    if (carriedTimer != 0) {
        carriedTimer--;
        return false;
    }
    timer--;
    if (timer < SHELL_SHAKE_TIME) {
        properties |= PROPERTY_1;
        s16 shake = shellExitRotationsX[(timer & 2) >> 1];
        rotation.x = upsideDown ? shake + 0x8000 : shake;
        if (timer == 0)
            return true;
    }
    return false;
}

void BuzzyBeetle::thrownStop()
{
    StageEntity::thrownStop();
    disableTileInteraction();
    collisionMgr.playerID = -1;
}

void BuzzyBeetle::thrown()
{
    StageEntity::thrown();
    enableTileInteraction();
    collisionMgr.playerID = linkedPlayerID;
    layShell();
}

bool BuzzyBeetle::updateCarried()
{
    if (!updateBeginShellExit())
        return StageEntity::updateCarried();
    direction = Game::getPlayer(linkedPlayerID)->direction;
    if (updateCarriedCollision()) {
        activeCollider.unlink();
        SND::playSFX(SFX_HIT, &position);
        getScorePointsRegular(1, 0, FX32(24), linkedPlayerID);
        defeat(0, FX32(3), GRAVITY, 0);
        return true;
    }
    released();
    leaveShell();
    updateStateID = UPDATE_MAIN;
    return true;
}

void BuzzyBeetle::released()
{
    StageEntity::released();
    carriedTimer = 0;
}

void BuzzyBeetle::grabbed()
{
    StageEntity::grabbed();
    if (timer > SHELL_SHAKE_TIME)
        carriedTimer = timer;
    stateID = STATE_IN_SHELL;
}

void BuzzyBeetle::shellStopped()
{
    StageEntity::shellStopped();
    disableTileInteraction();
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    collisionMgr.playerID = -1;
    kickedFaster = false;
    switchState(&BuzzyBeetle::inShellState, true);
}

void BuzzyBeetle::shellKicked()
{
    StageEntity::shellKicked();
    if (isInState(&BuzzyBeetle::ceilingState)) {        // it drops by itself: nobody gets the coins
        topSensor.flags |= TILE_FLAGS_BLOCKS;
        sideSensor.flags |= TILE_FLAGS_BLOCKS;
        collisionMgr.init(this, &droppedBottomSensor, &topSensor, &sideSensor, NULL);
        collisionMgr.playerID = -1;
    } else {
        topSensor.flags |= TILE_FLAGS_COINS | TILE_FLAGS_BLOCKS;
        sideSensor.flags |= TILE_FLAGS_COINS | TILE_FLAGS_BLOCKS;
        collisionMgr.init(this, &shellBottomSensor, &topSensor, &sideSensor, NULL);
        collisionMgr.playerID = linkedPlayerID;
    }
    layShell();
}

bool BuzzyBeetle::ceilingState(u32 again)
{
    if (updateStep == 0) {
        stateID = STATE_CEILING;
        model.init(0, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        velocity.x = velocitiesX[direction];
        rotation.y = ceilingRotationsY[direction];
        targetVelV = FX32(4);
        timer = false;
        updateStep++;
    } else if (updateStep != -1) {
        Vec2 distance;
        if (isMegaGroundPounded(viewID)) {
            onMegaGroundPound();
            return true;
        }
        updateVerticalVelocityClamped();
        applyMovement();
        Player* player = getClosestPlayer(&distance.x, &distance.y);
        collisionMgr.updateTopSensor(CollisionMgr::NOTHING);
        collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0);
        if (collisionMgr.collisionResult & CollisionMgr::CEILING_ANY) {
            timer = true;
            velocity.y = 0;
        } else if (timer) {                 // the ceiling ends here
            timer = false;
            position = lastPosition;
            switchState(&BuzzyBeetle::turnState, false);
            return true;
        } else {
            shellStarted(*player);
            return true;
        }
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            switchState(&BuzzyBeetle::turnState, false);
            return true;
        }
        if (distance.x > -DROP_RANGE && distance.x < DROP_RANGE) {
            shellStarted(*player);
            return true;
        }
        model.update();
    }
    return true;
}

bool BuzzyBeetle::updateRolling()
{
    StageEntity::updateRolling();
    if (targetVelocity.x == 0 && collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
        velocity.x = droppedVelocitiesX[direction];
        targetVelocity.x = velocity.x;
    }
    return true;
}

void BuzzyBeetle::shellStarted(Player& player)
{
    if (isInState(&BuzzyBeetle::inShellState)) {
        StageEntity::shellStarted(player);
        return;
    }
    // From the ceiling it falls straight down first.
    kickedFaster = true;
    position.y -= FX32(1);
    upsideDown = true;
    linkedPlayerID = player.linkedPlayerID;
    stateID = STATE_IN_SHELL;
    direction = getDirectionOf(player.position.x - position.x);
    shellKicked();
    playerCollisionCooldown[linkedPlayerID] = 0;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    targetVelocity.x = 0;
    targetVelocity.y = FX32(-4.5);
    targetVelocity.z = 0;
    updateStateID = UPDATE_ROLLING;
}

bool BuzzyBeetle::walkState(u32 again)
{
    if (updateStep == 0) {
        stateID = STATE_WALK;
        model.init(0, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        velocity.x = velocitiesX[direction];
        rotation.y = directionalRotationY[direction];
        accelV = GRAVITY;
        targetVelocity.y = FALL_SPEED;
        timer = 0;
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateSensors();
        if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
            velocity.y = 0;
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            switchState(&BuzzyBeetle::turnState, false);
            return true;
        }
        model.update();
    }
    return true;
}

bool BuzzyBeetle::updateState(u32 again)
{
    if (upsideDown) {
        u16 angle = rotation.x + 0x800;
        if (angle > 0x8000)
            angle = 0x8000;
        rotation.x = angle;
    }
    return (this->*updateFunction)(again);
}

bool BuzzyBeetle::switchState(StateFunction function, u32 again)
{
    if (updateFunction == function && !again)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(again);
    }
    lastUpdateFunction = updateFunction;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(again);
    return true;
}

Object* BuzzyBeetle::construct()
{
    return new BuzzyBeetle;
}

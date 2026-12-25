// ov042
#include "Actors/Spiny.hpp"
#include "Actors/Lakithunder.hpp"
#include "Actors/Lakitu.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"

enum {
    FILE_EGG_MODEL = FS_EXT_FILE_ID(0x5B0, 0xC70C),
    FILE_ANIMATION = FS_EXT_FILE_ID(0x5EA, 0xC70E),
    FILE_MODEL = FS_EXT_FILE_ID(0x5EB, 0xC70F),
    FILE_SHELL_MODEL = FS_EXT_FILE_ID(0x5EC, 0xC710)
};

enum { SFX_EGG = 0x7E };

enum { DIVE_COUNT = 2 };

enum {
    HOP_TIME = 10,
    TURN_HOP_TIME = 40
};

#define WALKING_SCALE FX32(1.6875)
#define SHELL_SCALE 0x1C59
#define EGG_SCALE FX32(2.0625)

#define ANIMATION_SPEED FX32(1.5)
#define GRAVITY FX32(-0.1875)
#define FALL_SPEED FX32(-4)
#define HOP_VELOCITY FX32(2)
#define BOUNCE_THRESHOLD FX32(0.1875)
#define FLOAT_SPEED FX32(1.5)
#define MIDDLE FX32(6)                  // its middle above its feet: where it turns, and where it is in a liquid

#define FALLING_SIDE_FLAGS (CollisionMgr::SENSOR_QUESTION_BLOCKS | CollisionMgr::SENSOR_BRICKS)
#define THROWN_SIDE_FLAGS (FALLING_SIDE_FLAGS | CollisionMgr::SENSOR_COINS)
#define THROWN_BOTTOM_FLAGS CollisionMgr::SENSOR_COINS
#define KICKED_SIDE_FLAGS (THROWN_SIDE_FLAGS | CollisionMgr::SENSOR_COIN_OUTLINES)
#define KICKED_BOTTOM_FLAGS (THROWN_BOTTOM_FLAGS | CollisionMgr::SENSOR_COIN_OUTLINES)

const s16 Spiny::shellExitRotationsX[2] = { 0xA00, -0xA00 };
const s16 Spiny::ceilingRotationsY[2] = { -0x6000, 0x6000 };
const fx16 Spiny::rollVelocitiesX[2] = { FX16(1.5), FX16(-1.5) };
const fx16 Spiny::eggVelocitiesX[2] = { FX16(0.75), FX16(-0.75) };
const s16 Spiny::turnRotationSpeeds[2][2] = { { 0x400, -0x400 }, { 0x800, -0x800 } };
const fx32 Spiny::eggBounceThresholds[2] = { BOUNCE_THRESHOLD, FX32(1.75) };
const fx32 Spiny::eggBounces[2] = { FX32(0.5), FX32(0.75) };
const fx16 Spiny::velocitiesX[2][2] = { { FX16(0.5), FX16(-0.5) }, { 0x1110, -0x1110 } };
const CollisionMgr::PointSensor Spiny::defaultTopSensor(CollisionMgr::SENSOR_POINT, 0, FX32(12));
const CollisionMgr::PointSensor Spiny::defaultBottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor Spiny::defaultSideSensor(CollisionMgr::SENSOR_POINT, FX32(6), FX32(6));
const CollisionMgr::PointSensor Spiny::eggTopSensor(CollisionMgr::SENSOR_POINT, 0, FX32(12));
const CollisionMgr::PointSensor Spiny::eggBottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor Spiny::eggSideSensor(CollisionMgr::SENSOR_POINT, FX32(6), FX32(6));
const CollisionMgr::LineSensorH Spiny::fallingBottomSensor(CollisionMgr::SENSOR_LINE, FX32(-3), FX32(2), 0);
const AcConfig Spiny::defaultAcConfig = {
    { 0, FX32(6), FX32(8), FX32(6) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0,
    damagePlayerCallback
};

const ActorProfile Spiny::profile = { construct, 0x28, 0x36, loadResources };
const ActorProfile CeilingSpiny::profile = { construct, 0x7B, 0x8E, loadResources };

inline fx32 Spiny::getWalkVelocity() const
{
    return velocitiesX[(settings & SETTING_FAST) >> SETTING_FAST_SHIFT][direction];
}

inline void Spiny::setScale(fx32 size)
{
    scale.x = size;
    scale.y = size;
    scale.z = size;
}

inline void Spiny::setForm(Form newForm, fx32 size)
{
    form = newForm;
    setScale(size);
}

inline void Spiny::setDirection(u8 newDirection)
{
    direction = newDirection;
    rotation.y = directionalRotationY[newDirection];
}

inline void Spiny::setWalkingSensors()
{
    topSensor = defaultTopSensor;
    bottomSensor = defaultBottomSensor;
    sideSensor = defaultSideSensor;
}

inline void Spiny::setEggSensors()
{
    topSensor = eggTopSensor;
    bottomSensor = eggBottomSensor;
    sideSensor = eggSideSensor;
}

inline void Spiny::initSensors()
{
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
}

inline void Spiny::linkCollider()
{
    acConfig = defaultAcConfig;
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
}

inline void Spiny::updateSensors()
{
    updateBottomSensor();
    updateTopSensor();
    updateSideSensors();
}

inline void Spiny::setTileInteraction(u32 sideFlags, u32 bottomFlags)
{
    topSensor.flags |= (CollisionMgr::SensorFlags)sideFlags;
    bottomSensor.flags |= (CollisionMgr::SensorFlags)bottomFlags;
    sideSensor.flags |= (CollisionMgr::SensorFlags)sideFlags;
}

inline void Spiny::clearTileInteraction(u32 sideFlags, u32 bottomFlags)
{
    topSensor.flags &= (CollisionMgr::SensorFlags)~sideFlags;
    bottomSensor.flags &= (CollisionMgr::SensorFlags)~bottomFlags;
    sideSensor.flags &= (CollisionMgr::SensorFlags)~sideFlags;
}

inline bool Spiny::touchesLiquid() const
{
    return CollisionMgr::getLiquidCollision(position.x, position.y + MIDDLE, NULL, -1) != 0;
}

// The first times it goes under, then it stays at the surface.
inline void Spiny::floatOnLiquid(fx32 drag, fx32 fallSpeed)
{
    inLiquid = CollisionMgr::getLiquidCollision(position.x, position.y + MIDDLE, NULL, -1);
    if (inLiquid) {
        if (!wasInLiquid) {
            countDown(dives);
            if (!(collisionMgr.collisionResult & CollisionMgr::GROUND_ANY))
                position.y = Stage::liquidPosition[Game::localPlayerID] - MIDDLE;
        }
        accelH = drag;
        targetVelV = FLOAT_SPEED;
    } else {
        if (dives == 0 && !(collisionMgr.collisionResult & CollisionMgr::GROUND_ANY))
            position.y = Stage::liquidPosition[Game::localPlayerID] - MIDDLE;
        accelH = 0;
        targetVelV = fallSpeed;
    }
}

inline void Spiny::reverse()
{
    velocity.x = -velocity.x;
    targetVelocity.x = -targetVelocity.x;
}

inline void Spiny::bounceOffWalls()
{
    if (collisionMgr.collisionResult & CollisionMgr::WALL_ANY) {
        setDirection(direction ^ 1);
        reverse();
    }
}

inline void Spiny::layShell()
{
    properties |= PROPERTY_1;
    rotation.x = upsideDown ? -0x8000 : 0;
}

inline void Spiny::walkToPlayer()
{
    direction = getHorizontalDirectionToPlayer(position);
    upsideDown = false;
    rotation.x = 0;
    velocity.x = getWalkVelocity();
    switchState(&Spiny::walkState);
}

inline bool Spiny::isShakenOff() const
{
    u32 trigger = Stage::globalCollisionTrigger;
    return (trigger & (COLLISION_GROUND_POUND_0 | COLLISION_AIR_GROUND_POUND_0)
            && Stage::megaGroundPoundViews[0] & 1 << viewID)
        || (trigger & (COLLISION_GROUND_POUND_1 | COLLISION_AIR_GROUND_POUND_1)
            && Stage::megaGroundPoundViews[1] & 1 << viewID);
}

inline void Spiny::releaseFromHands()
{
    if (updateStateID == UPDATE_MAIN)
        return;
    if (updateStateID == UPDATE_ROLLING)
        shellStopped();
    else if (updateStateID == UPDATE_DROPPED)
        thrownStop();
    else if (updateStateID == UPDATE_CARRIED)
        released();
    updateStateID = UPDATE_MAIN;
}

inline void Spiny::drawBody(const Vec3& place, const Vec3s& angle)
{
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angle.y);
    MTX::rotateZ(Game::modelMatrix, angle.z);
    MTX::translate(Game::modelMatrix, 0, MIDDLE, 0);
    MTX::rotateX(Game::modelMatrix, angle.x);
    MTX::translate(Game::modelMatrix, 0, -MIDDLE, 0);
    if (form == FORM_WALKING || form == FORM_CEILING)
        model.drawAt(Game::modelMatrix, &wiggleScale);
    else
        shellModel.drawAt(Game::modelMatrix, &wiggleScale);
}

Spiny* Spiny::spawn(const Vec3& position, u32 settings)
{
    u32 bits = settings & (SETTING_FORM | SETTING_STAYS_EGG | SETTING_FAST | SETTING_BOUNCY);
    return static_cast<Spiny*>(spawnActor(SPINY, bits | SETTING_UNK8000, &position, NULL, NULL, NULL));
}

// It only notes it: onRender() still has to follow the Lakitu.
bool Spiny::skipRender()
{
    FxRect box = getBoxAround(renderSize);
    notDrawn = false;
    if (Stage::isOutsideCamera(position, box, Game::localPlayerID))
        notDrawn = true;
    return false;
}

bool Spiny::hurtPlayer(Player& player)
{
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return false;
    u8 side = isInFrontOfTarget(player);
    if (direction != side) {
        setDirection(side);
        reverse();
    }
    return true;
}

void Spiny::onGroundPound()
{
    Player& player = *Game::getPlayer(linkedPlayerID);
    u8 side = isBehindTarget(player);
    if (isInState(&Spiny::inShellState) || player.getShellState() == SHELL_IDLE || id == CEILING_SPINY) {
        if (player.getShellState() == SHELL_IDLE && form == FORM_EGG) {
            rotation.y = directionalRotationY[direction];
            onFireballHit();
            return;
        }
        Vec3 place((collisionSelfPos.x + collisionActorPos.x) >> 1, (collisionSelfPos.y + collisionActorPos.y) >> 1,
                   FX32(512));
        Particle::Handler::createParticle(0xB6, place);
        Particle::Handler::createParticle(0xB7, place);
        Particle::Handler::createParticle(0xB8, place);
        Particle::Handler::createParticle(0xB9, place);
        switchState(&Spiny::inShellState);
        kickedFaster = true;
        shellStarted(player);
        targetVelocity.x = groundPoundedSpeed[side];
        velocity.x = targetVelocity.x;
        return;
    }
    hurtPlayer(player);
}

void Spiny::onMegaKicked()
{
    rotation.y = directionalRotationY[direction];
    StageEntity::onMegaKicked();
}

void Spiny::onMegaHit()
{
    rotation.y = directionalRotationY[direction];
    StageEntity::onMegaHit();
}

void Spiny::onFireballHit()
{
    rotation.y = directionalRotationY[direction];
    StageEntity::onFireballHit();
}

void Spiny::onStarmanHit()
{
    rotation.y = directionalRotationY[direction];
    StageEntity::onStarmanHit();
}

void Spiny::onEntityHit()
{
    rotation.y = directionalRotationY[direction];
    StageEntity::onEntityHit();
}

void Spiny::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    activeCollider.unlink();
    if (form != FORM_EGG || !(settings & SETTING_STAYS_EGG))
        setForm(FORM_SHELL, SHELL_SCALE);
    rotation.y = directionalRotationY[direction];
    StageEntity::defeat(velocityX, velocityY, accelY, arg);
}

void Spiny::onBlockHit()
{
    SND::playSFX(SFX_HIT, &position);
    releaseFromHands();
    direction = blockHitDirection;
    if (form == FORM_EGG && settings & SETTING_STAYS_EGG) {
        knockOff(FX32(3), GRAVITY);
        return;
    }
    upsideDown = true;
    velocity.x = directionalDefeatedHVelocity[direction] >> 1;
    velocity.y = FX32(3.5);
    velocity.z = 0;
    updateStep = 0;
    switchState(&Spiny::inShellState);
}

void Spiny::updateAnimation()
{
    if (updateStateID == UPDATE_DROPPED || updateStateID == UPDATE_ROLLING)
        rotation.y += rollingRotationYVelocity[direction];
}

s32 Spiny::onDestroy()
{
    for (s32 i = 0; i < Game::getPlayerCount(); i++) {
        Player* player = Game::getPlayer(i);
        if (player != NULL && player->linkedActor == this)
            player->removeLinkedActor(*this);
    }
    return true;
}

void Spiny::onCleanupResources()
{
}

s32 Spiny::onRender()
{
    if (held) {
        const Lakitu* lakitu = (Lakitu*)ProcessManager::getObjectByID(lakituGUID);
        if (lakitu != NULL) {
            position = lakitu->handPosition;
        } else {
            const Lakithunder* lakithunder = (Lakithunder*)ProcessManager::getObjectByID(thunderLakituGUID);
            if (lakithunder != NULL)
                position = lakithunder->handPosition;
        }
    }
    if (notDrawn)
        return true;
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    applyFireballWiggle();
    if (form == FORM_EGG) {
        place.y += MIDDLE;
        MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
        MTX::rotateY(Game::modelMatrix, angle.y);
        MTX::rotateZ(Game::modelMatrix, angle.z);
        MTX::rotateX(Game::modelMatrix, angle.x);
        eggModel.drawAt(Game::modelMatrix, &wiggleScale);
        return true;
    }
    place.y -= FX32(1);
    drawBody(place, angle);
    if (Game::wrapType == Game::WRAP_STATIC) {
        // At the edge half of it is on the other side.
        bool twice = false;
        if (place.x < FX32(16)) {
            place.x += FX32(256);
            twice = true;
        } else if (place.x > FX32(240)) {
            place.x -= FX32(256);
            twice = true;
        }
        if (twice)
            drawBody(place, angle);
    }
    return true;
}

void Spiny::damagePlayer(ActiveCollider& self, Player& player)
{
    if (held)
        return;
    if (player.constrainedMovement == Player::CONSTRAINED_TORNADO) {
        playerCollisionCooldown[player.linkedPlayerID] = 32;
        return;
    }
    u8 side = getDirectionOf(self.intersectionDistX[GROUP_PLAYER]);
    fx32 distanceY = self.intersectionDistY[GROUP_PLAYER];
    if (player.getShellState() == SHELL_IDLE) {
        if ((side == RIGHT && player.velH > 0) || (side != RIGHT && player.velH < 0))
            player.velH = 0;
        if (direction != side && isInState(&Spiny::walkState))
            switchState(&Spiny::turnState);
        return;
    }
    if (isInState(&Spiny::inShellState)) {
        if (!tryGrab(player))
            shellStarted(player);
        return;
    }
    // While it hops, it doesn't hurt a player above that it only just touches.
    if (danceTimer != 0 && distanceY < 0 && -(distanceY << 1) < FX32(6)) {
        playerCollisionCooldown[player.linkedPlayerID] = 0;
        return;
    }
    hurtPlayer(player);
}

void Spiny::entityCollision(ActiveCollider& self, StageActor& actor)
{
    fx32 distance = activeCollider.intersectionDistX[GROUP_ENTITY];
    if (!isInState(&Spiny::walkState))
        return;
    if ((direction == LEFT && distance > 0) || (direction == RIGHT && distance < 0))
        switchState(&Spiny::turnState);
}

void Spiny::comeOut()
{
    form = FORM_WALKING;
    rotation.x = 0;
    setWalkingSensors();
    activeCollider.config.rect.halfWidth = FX32(8);
    setScale(WALKING_SCALE);
}

bool Spiny::updateMain()
{
    wasInLiquid = inLiquid;
    updateState();
    if (checkCrushed()) {
        getScorePointsRegular(1, 0, FX32(24), 0);
        onFatalDamage();
        return true;
    }
    if (form == FORM_EGG) {
        if (checkLavaCollision(position)) {
            onFatalDamage();
            return true;
        }
        Vec3 middle(position);
        middle.y += MIDDLE;
        liquidFlag = updateLiquidPhysics(middle, GRAVITY);
    } else if (form == FORM_CEILING) {
        updateLiquids(-GRAVITY);
    } else {
        updateLiquids(GRAVITY);
    }
    if (!isInState(&Spiny::heldState))
        destroyInactive(0);
    lastLiquidPosition = Stage::liquidPosition[Game::localPlayerID];
    return true;
}

s32 Spiny::onCreate()
{
    form = id == CEILING_SPINY ? FORM_CEILING : settings & SETTING_FORM;
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    lakituGUID = 0;
    thunderLakituGUID = 0;
    properties = IS_SHELL | NO_SLIDING | SPLASHES | PROPERTY_1;
    activeSize.x = 16;
    activeSize.y = 16;
    viewOffset.x = 0;
    viewOffset.y = 8;
    renderSize.x = 16;
    renderSize.y = 16;
    lastLiquidPosition = Stage::liquidPosition[Game::localPlayerID];
    if (form == FORM_EGG) {
        setEggSensors();
    } else {
        linkCollider();
        direction = getHorizontalDirectionToPlayer(position);
        setWalkingSensors();
    }
    initSensors();
    collisionMgr.lastPosition.x = position.x;
    carryWeight = CARRY_LIGHT;
    releaseMode = RELEASE_DROP;
    centerOffset.x = 0;
    centerOffset.y = MIDDLE;
    centerOffset.z = 0;
    timer = 0;
    rotation.y = directionalRotationY[direction];
    targetVelocity.x = 0;
    targetVelocity.y = FALL_SPEED;
    targetVelocity.z = 0;
    dives = DIVE_COUNT;
    danceTimer = 0;

    if (form == FORM_CEILING) {
        position.y += FX32(6);
        onCeiling = false;
        switchState(&Spiny::ceilingState);
    } else if (form == FORM_EGG) {
        switchState(&Spiny::heldState);
    } else if (form == FORM_SHELL) {
        velocity.y = 0;
        switchState(&Spiny::inShellState);
    } else if (form == FORM_SHELL_UPSIDE_DOWN) {
        form = FORM_SHELL;
        upsideDown = true;
        rotation.x = -0x8000;
        velocity.y = 0;
        switchState(&Spiny::inShellState);
    } else {
        velocity.x = getWalkVelocity();
        switchState(&Spiny::walkState);
    }
    return true;
}

bool Spiny::openState()
{
    if (updateStep == 0) {
        comeOut();
        upsideDown = false;
        rotation.x = -0x8000;
        timer = 0x8000;
        targetVelocity.x = 0;
        targetVelV = FALL_SPEED;
        updateStep++;
    } else if (updateStep == -1) {
        accelH = 0;
    } else {
        updateVerticalVelocityClamped();
        applyMovement();
        updateSensors();
        if (touchesLiquid()) {
            switchState(&Spiny::curlUpState);
            return true;
        }
        updateBounce(BOUNCE_THRESHOLD, FX32(1), FX32(0.5));
        if (collisionMgr.collisionResult & CollisionMgr::CEILING_ANY)
            velocity.y = 0;
        bounceOffWalls();
        rotation.x += 0xC00;
        timer -= 0xC00;
        if (timer > 0x8000) {           // below 0
            switchState(&Spiny::walkState);
            return true;
        }
    }
    return true;
}

bool Spiny::curlUpState()
{
    if (updateStep == 0) {
        timer = 0x8000;
        targetVelocity.x = 0;
        updateStep++;
    } else if (updateStep == -1) {
        if (form != FORM_EGG) {
            setForm(FORM_EGG, WALKING_SCALE);
            rotation.y = directionalRotationY[direction];
            setEggSensors();
            activeCollider.config.rect.halfWidth = FX32(6);
        }
        accelH = 0;
    } else {
        updateHorizontalVelocity();
        updateVerticalVelocityClamped();
        applyMovement();
        updateSensors();
        floatOnLiquid(0x60, FALL_SPEED);
        updateBounce(BOUNCE_THRESHOLD, FX32(1), FX32(0.5));
        if (collisionMgr.collisionResult & CollisionMgr::CEILING_ANY)
            velocity.y = 0;
        bounceOffWalls();
        rotation.x -= 0x800;
        timer -= 0x800;
        if (timer == 0) {
            switchState(&Spiny::eggState);
            return true;
        }
    }
    return true;
}

bool Spiny::turnState()
{
    if (updateStep == 0) {
        model.init(0, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        velocity.x = 0;
        velocity.z = 0;
        direction ^= 1;
        updateStep++;
    } else if (updateStep != -1) {
        model.update();
        bool onItsCeiling = form == FORM_CEILING;
        if (onItsCeiling) {
            if (isShakenOff()) {
                onMegaGroundPound();
                return true;
            }
            velocity.y = 0;
        } else {
            updateVerticalVelocity();
        }
        applyMovement();
        updateSensors();
        if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
            velocity.y = 0;
            if (!onItsCeiling && SND::bgmVariables[2] > 0) {
                danceTimer = TURN_HOP_TIME;
                velocity.y = HOP_VELOCITY;
            }
        }
        if (touchesLiquid()) {
            switchState(&Spiny::curlUpState);
            return true;
        }
        rotation.y += turnRotationSpeeds[(settings & SETTING_FAST) >> SETTING_FAST_SHIFT][direction];
        if (rotation.y != (onItsCeiling ? ceilingRotationsY : directionalRotationY)[direction])
            return true;
        velocity.x = getWalkVelocity();
        if (onItsCeiling)
            switchState(&Spiny::ceilingState);
        else
            switchState(&Spiny::walkState);
    }
    return true;
}

void Spiny::thrownStop()
{
    StageEntity::thrownStop();
    clearTileInteraction(THROWN_SIDE_FLAGS, THROWN_BOTTOM_FLAGS);
    collisionMgr.playerID = -1;
}

void Spiny::thrown()
{
    StageEntity::thrown();
    setTileInteraction(THROWN_SIDE_FLAGS, THROWN_BOTTOM_FLAGS);
    collisionMgr.playerID = linkedPlayerID;
    layShell();
}

bool Spiny::updateCarried()
{
    if (!updateShellTimer())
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
    updateStateID = UPDATE_MAIN;
    walkToPlayer();
    return true;
}

void Spiny::released()
{
    StageEntity::released();
    carriedTimer = 0;
}

void Spiny::grabbed()
{
    StageEntity::grabbed();
    if (timer > SHELL_SHAKE_TIME)
        carriedTimer = timer;
    setForm(FORM_SHELL, SHELL_SCALE);
}

void Spiny::shellStopped()
{
    StageEntity::shellStopped();
    clearTileInteraction(KICKED_SIDE_FLAGS, KICKED_BOTTOM_FLAGS);
    initSensors();
    collisionMgr.playerID = -1;
    kickedFaster = false;
    updateStep = 0;
    switchState(&Spiny::inShellState);
}

void Spiny::shellKicked()
{
    StageEntity::shellKicked();
    setTileInteraction(KICKED_SIDE_FLAGS, KICKED_BOTTOM_FLAGS);
    collisionMgr.init(this, &shellBottomSensor, &topSensor, &sideSensor, NULL);
    collisionMgr.playerID = linkedPlayerID;
    layShell();
}

bool Spiny::updateRolling()
{
    StageEntity::updateRolling();
    if (touchesLiquid()) {
        shellStopped();
        updateStateID = UPDATE_MAIN;
        switchState(&Spiny::curlUpState);
        return true;
    }
    // It fell from the ceiling and rolls on from where it lands.
    if (targetVelocity.x == 0 && collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
        dives = DIVE_COUNT;
        velocity.x = rollVelocitiesX[direction];
        targetVelocity.x = velocity.x;
        initSensors();
    }
    return true;
}

bool Spiny::updateDropped()
{
    StageEntity::updateDropped();
    if (touchesLiquid()) {
        thrownStop();
        updateStateID = UPDATE_MAIN;
        switchState(&Spiny::curlUpState);
    }
    return true;
}

// Also used for one that lets itself fall from the ceiling.
void Spiny::shellStarted(Player& player)
{
    if (isInState(&Spiny::inShellState)) {
        StageEntity::shellStarted(player);
        return;
    }
    kickedFaster = true;
    position.y -= FX32(1);
    linkedPlayerID = player.linkedPlayerID;
    form = FORM_SHELL;
    upsideDown = true;
    rotation.x = -0x8000;
    direction = player.position.x - position.x >= 0 ? RIGHT : LEFT;
    accelV = GRAVITY;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    targetVelocity.x = 0;
    targetVelocity.y = FX32(-4.5);
    targetVelocity.z = 0;
    startAttack(AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_BULLET), shellActiveCallback);
    setTileInteraction(FALLING_SIDE_FLAGS, 0);
    if (isInState(&Spiny::ceilingState))
        collisionMgr.init(this, &fallingBottomSensor, &topSensor, &sideSensor, NULL);
    collisionMgr.playerID = linkedPlayerID;
    updateStateID = UPDATE_ROLLING;
}

bool Spiny::ceilingState()
{
    if (updateStep == 0) {
        setScale(WALKING_SCALE);
        model.init(0, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        rotation.y = ceilingRotationsY[direction];
        rotation.x = -0x8000;
        if (!onCeiling) {
            s32 distanceX, distanceY;
            Player* player = getClosestPlayer(&distanceX, &distanceY);
            if (!collisionMgr.updateTopSensor((CollisionMgr::Result)0)) {
                shellStarted(*player);
                return true;
            }
        }
        velocity.x = getWalkVelocity();
        velocity.y = 0;
        velocity.z = 0;
        accelV = -GRAVITY;
        onCeiling = true;
        updateStep++;
    } else if (updateStep == -1) {
        if (!staysOnCeiling) {
            setTileInteraction(FALLING_SIDE_FLAGS, 0);
            initSensors();
        }
    } else {
        if (isShakenOff()) {
            onMegaGroundPound();
            return true;
        }
        updateVerticalVelocity();
        applyMovement();
        CollisionMgr::Result ceiling = collisionMgr.updateTopSensor((CollisionMgr::Result)0);
        if (ceiling)
            velocity.y = 0;
        if (touchesLiquid()) {
            switchState(&Spiny::curlUpState);
            return true;
        }
        staysOnCeiling = false;
        if (updateSideSensors()) {
            accelV = 0;
            staysOnCeiling = true;
            switchState(&Spiny::turnState);
            return true;
        }
        if (!ceiling) {
            velocity.y = 0;
            accelV = 0;
            staysOnCeiling = true;
            switchState(&Spiny::turnState);
            return true;
        }
        s32 distanceX, distanceY;
        Player* player = getClosestPlayer(&distanceX, &distanceY);
        if (distanceX > -64 && distanceX < 64) {
            shellStarted(*player);
            return true;
        }
        model.update();
    }
    return true;
}

bool Spiny::inShellState()
{
    if (updateStep == 0) {
        setForm(FORM_SHELL, SHELL_SCALE);
        scoreCombo = 0;
        timer = SHELL_TIME;
        properties &= ~PROPERTY_1;
        accelV = GRAVITY;
        targetVelocity.y = FALL_SPEED;
        rotation.y = directionalRotationY[direction];
        updateStep++;
    } else if (updateStep == -1) {
        properties |= PROPERTY_1;
    } else {
        updateVerticalVelocity();
        applyMovement();
        updateSensors();
        if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
            updateBounce(BOUNCE_THRESHOLD, FX32(0.5), FX32(0.5));
        if (collisionMgr.collisionResult & CollisionMgr::CEILING_ANY)
            velocity.y = 0;
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            direction ^= 1;
            reverse();
        }
        if (touchesLiquid()) {
            switchState(&Spiny::curlUpState);
            return true;
        }
        if (updateShellTimer())
            walkToPlayer();
    }
    return true;
}

bool Spiny::updateShellTimer()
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

bool Spiny::walkState()
{
    if (updateStep == 0) {
        setForm(FORM_WALKING, WALKING_SCALE);
        model.init(0, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        rotation.y = directionalRotationY[direction];
        velocity.z = 0;
        targetVelocity.y = FALL_SPEED;
        dives = DIVE_COUNT;
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateSensors();
        if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
            velocity.y = 0;
            if (danceTimer != 0) {
                danceTimer--;
                velocity.x = danceTimer != 0 ? 0 : getWalkVelocity();
            }
            if (SND::bgmVariables[2] > 0) {
                velocity.y = HOP_VELOCITY;
                danceTimer = HOP_TIME;
                switchState(&Spiny::turnState);
                return true;
            }
            if (lastUpdateFunction == &Spiny::openState) {
                if (direction != playerSide) {
                    switchState(&Spiny::turnState);
                    return true;
                }
                velocity.x = getWalkVelocity();
            }
        }
        if (touchesLiquid()) {
            switchState(&Spiny::curlUpState);
            return true;
        }
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            switchState(&Spiny::turnState);
            return true;
        }
        if (danceTimer == 0 || !(collisionMgr.collisionResult & CollisionMgr::GROUND_ANY))
            model.update();
    }
    return true;
}

bool Spiny::eggState()
{
    u32 bouncy = (settings & SETTING_BOUNCY) >> SETTING_BOUNCY_SHIFT;
    if (updateStep == 0) {
        setScale(EGG_SCALE);
        timer = 0;
        SND::playSFX(SFX_EGG, &position);
        targetVelocity.x = 0;
        eggRolls = false;
        updateStep++;
    } else if (updateStep == -1) {
        accelH = 0;
        accelV = GRAVITY;
    } else {
        updateHorizontalVelocity();
        updateVerticalVelocityClamped();
        applyMovement();
        updateSensors();
        if (topSensor.flags & CollisionMgr::SENSOR_DONT_MOVE) {
            // It was let go inside of something: nothing stops it until it is out.
            if (collisionMgr.collisionResult) {
                collisionMgr.collisionResult = (CollisionMgr::Result)0;
            } else {
                clearTileInteraction(CollisionMgr::SENSOR_DONT_MOVE, CollisionMgr::SENSOR_DONT_MOVE);
                initSensors();
            }
        }
        floatOnLiquid(0x80, FX32(-3));
        if (collisionMgr.collisionResult & CollisionMgr::CEILING_ANY)
            velocity.y = 0;
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            setDirection(direction ^ 1);
            velocity.x = -velocity.x;
            if (!(collisionMgr.collisionResult & CollisionMgr::GROUND_ANY))
                velocity.x >>= 1;
            targetVelocity.x = -targetVelocity.x;
        }

        if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
            updateBounce(eggBounceThresholds[bouncy], eggRolls ? FX32(1) : FX32(0.875), eggBounces[bouncy]);
            if (timer == 0) {                       // the first time it lands
                timer++;
                if (bouncy)
                    velocity.y = FX32(4);
                playerSide = getHorizontalDirectionToPlayer(position);
                if (!inLiquid && dives == 0 && !(settings & SETTING_STAYS_EGG)) {
                    velocity.y = HOP_VELOCITY;
                    switchState(&Spiny::openState);
                    return true;
                }
            } else if (!eggRolls && velocity.y == 0 && cooldownA == 0) {
                if (!(settings & SETTING_STAYS_EGG)) {
                    velocity.y = HOP_VELOCITY;
                    switchState(&Spiny::openState);
                    return true;
                }
                setDirection(playerSide);
                velocity.x = eggVelocitiesX[direction];
                eggRolls = true;
            }
            dives = DIVE_COUNT;
        } else {
            cooldownA = 12;
        }

        s16 spin = MATH_ABS(velocity.x) >> 1;
        s16 maxSpin = settings & SETTING_BOUNCY ? 0x800 : 0x400;
        rotation.x += spin > maxSpin ? maxSpin : spin;
    }
    return true;
}

bool Spiny::heldState()
{
    if (updateStep == 0) {
        setForm(FORM_EGG, EGG_SCALE);
        updateStep++;
    } else if (updateStep == -1) {
        linkCollider();
        activeCollider.config.rect.halfWidth = FX32(6);
        rotation.y = directionalRotationY[direction];
    } else if (!held) {
        setTileInteraction(CollisionMgr::SENSOR_DONT_MOVE, CollisionMgr::SENSOR_DONT_MOVE);
        initSensors();
        position.z = FX32(128);
        switchState(&Spiny::eggState);
        return true;
    }
    return true;
}

bool Spiny::updateState()
{
    if (upsideDown) {
        u16 angle = rotation.x + 0x800;
        if (angle > 0x8000)
            angle = 0x8000;
        rotation.x = angle;
    }
    return (this->*updateFunction)();
}

bool Spiny::switchState(StateFunction function)
{
    if (updateFunction != function) {
        if (isSet(updateFunction)) {
            updateStep = -1;
            (this->*updateFunction)();
        }
        lastUpdateFunction = updateFunction;
        updateFunction = function;
        updateStep = 0;
        (this->*updateFunction)();
    }
    return true;
}

bool Spiny::onPrepareResources()
{
    if (!eggModel.create(FS::Cache::getFile(FILE_EGG_MODEL), 0, 0))
        return false;
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return shellModel.create(FS::Cache::getFile(FILE_SHELL_MODEL), 0, 0);
}

bool Spiny::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_SHELL_MODEL, false);
    FS::Cache::loadFile(FILE_EGG_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* CeilingSpiny::construct()
{
    return new Spiny;
}

Object* Spiny::construct()
{
    return new Spiny;
}

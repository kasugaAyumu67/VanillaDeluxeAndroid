// ov034
#include "Actors/Whomp.hpp"
#include "Actors/Coin.hpp"
#include "Game/Game.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

enum {
    FILE_ANIMATION = 0x4BB,
    FILE_MODEL = 0x4BC
};

enum {
    SFX_WHOMP_STEP = 0x89,
    SFX_WHOMP_LAND = 0x8A,
    SFX_WHOMP_BREAK = 0x8B
};

enum { OBJECT_COIN = 0x42 };
enum { SHAKE_WHOMP = 3 };                   // of ViewShaker

enum { LIE_TIME = 256, SHAKE_TIME = 34, WALK_TIME = 192 };

#define GRAVITY FX32(-0.1875)
#define FALL_ROTATION 0x400
#define RAISE_ROTATION 0x100
#define LYING_ROTATION 0x4000

const s16 Whomp::shakeVelocities[2] = { 0x200, -0x200 };
const fx32 Whomp::runVelocities[2] = { FX32(1), FX32(-1) };
const fx32 Whomp::walkVelocities[2] = { FX32(0.25), FX32(-0.25) };
const fx32 Whomp::tileOffsets[2] = { FX32(16), FX32(-16) };
const fx32 Whomp::coinOffsets[2] = { FX32(24), FX32(-24) };
const fx32 Whomp::attackRanges[2] = { FX32(40), FX32(64) };
const CollisionMgr::PointSensor Whomp::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor Whomp::sideSensor(CollisionMgr::SENSOR_POINT, FX32(16), FX32(24));
const AcConfig Whomp::acConfig = {
    { 0, 0, 0, 0 }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), 0, 0, simplePlayerActiveCallback
};

const Whomp::StateFunction Whomp::walkTurnFunction = &Whomp::walkTurnState;
const Whomp::StateFunction Whomp::stillLandFunction = &Whomp::stillLandState;
const Whomp::StateFunction Whomp::breakFunction = &Whomp::breakState;
const Whomp::StateFunction Whomp::stillRaiseFunction = &Whomp::stillRaiseState;
const Whomp::StateFunction Whomp::stillFallFunction = &Whomp::stillFallState;
const Whomp::StateFunction Whomp::stillJumpFunction = &Whomp::stillJumpState;
const Whomp::StateFunction Whomp::stillIdleFunction = &Whomp::stillIdleState;
const Whomp::StateFunction Whomp::walkRaiseFunction = &Whomp::walkRaiseState;
const Whomp::StateFunction Whomp::walkLandFunction = &Whomp::walkLandState;
const Whomp::StateFunction Whomp::walkIdleFunction = &Whomp::walkIdleState;
const Whomp::StateFunction Whomp::walkFallFunction = &Whomp::walkFallState;
const Whomp::StateFunction Whomp::walkJumpFunction = &Whomp::walkJumpState;
const Whomp::StateFunction Whomp::walkRunFunction = &Whomp::walkRunState;

const ActorProfile Whomp::profile = { construct, 0x49, 0x55, loadResources };

inline void Whomp::moveOnGround()
{
    updateVerticalVelocity();
    applyMovement();
    if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
        velocity.y = 0;
}

inline bool Whomp::shake()
{
    landTimer--;
    if (landTimer >= SHAKE_TIME)
        return false;
    shakeTimer++;
    if (shakeTimer >= 2) {
        shakeTimer = 0;
        shakeState ^= 1;
    }
    return true;
}

inline void Whomp::jump()
{
    velocity.x = 0;
    velocity.y = FX32(3);
    model.init(ANIMATION_JUMP, FrameCtrl::ONCE, FX32(0.5), 0);
}

// It hangs in the air until the animation is over.
inline bool Whomp::hasJumped()
{
    updateVerticalVelocity();
    applyMovement();
    if (velocity.y < 0) {
        velocity.y = 0;
        accelV = 0;
    }
    return model.finished() && velocity.y == 0;
}

inline void Whomp::raise()
{
    rotation.x -= RAISE_ROTATION;
    if (rotation.x <= 0)
        rotation.x = 0;
}

inline void Whomp::spawnCoin() const
{
    Vec3 place(position.x + coinOffsets[direction], position.y + FX32(4), 0);
    spawnActor(OBJECT_COIN, Coin::TYPE_JUMPING, &place, NULL, NULL, NULL);
}

Whomp::~Whomp()
{
}

s32 Whomp::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    place.x += renderOffset.x;
    place.y += renderOffset.y;
    applyFireballWiggle();
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    if (still) {
        MTX::rotateX(Game::modelMatrix, angle.x);
        MTX::rotateY(Game::modelMatrix, angle.y);
        MTX::rotateZ(Game::modelMatrix, angle.z);
    } else {
        fx32 pivotY = rotationTranslation.y;
        MTX::rotateY(Game::modelMatrix, angle.y);
        MTX::translate(Game::modelMatrix, 0, pivotY, 0);
        MTX::rotateX(Game::modelMatrix, angle.x);
        MTX::translate(Game::modelMatrix, 0, -pivotY, 0);
        MTX::rotateY(Game::modelMatrix, landShakeRotation);
        MTX::rotateZ(Game::modelMatrix, angle.z);
    }
    model.drawAt(Game::modelMatrix, &wiggleScale);
    return true;
}

bool Whomp::updateMain()
{
    updateState();
    destroyInactive(0);
    simplePlayerCollisionResult = 0;
    return true;
}

s32 Whomp::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    initSettings = settings;
    large = initSettings & SETTING_LARGE;
    still = initSettings >> SETTING_STILL_SHIFT & 0xF;
    unk4F4 = position.y;
    unk4F0 = position.y + FX32(8);
    collisionType &= ~(COLLISION_GROUND_POUND_0 | COLLISION_GROUND_POUND_1);
    if (!large) {
        scale.x = FX32(1.625);
        scale.y = FX32(1.625);
        scale.z = FX32(1.625);
    } else {
        scale.x = FX32(2);
        scale.y = FX32(2);
        scale.z = FX32(2);
    }
    if (!still) {
        lyingBoxRight.y = large ? FX_Mul(scale.y, FX32(5)) : FX_Mul(scale.y, FX32(4));
        lyingBoxRight.x = FX_Mul(scale.x, FX32(14));
        lyingBoxRight.halfWidth = FX_Mul(scale.x, FX32(24));
        lyingBoxRight.halfHeight = FX_Mul(scale.y, FX32(5));
        lyingBoxLeft.x = FX_Mul(scale.x, FX32(-14));
        lyingBoxLeft.y = lyingBoxRight.y;
        lyingBoxLeft.halfWidth = lyingBoxRight.halfWidth;
        lyingBoxLeft.halfHeight = lyingBoxRight.halfHeight;
        standingBox.x = 0;
        standingBox.y = FX_Mul(scale.y, FX32(23));
        standingBox.halfWidth = FX_Mul(scale.x, FX32(16));
        standingBox.halfHeight = FX_Mul(scale.y, FX32(23));
        rotationTranslation.x = 0;
        rotationTranslation.y = FX32(10);
        renderOffset.x = 0;
        renderOffset.y = 0;
    } else {
        lyingBoxRight.x = 0;
        lyingBoxRight.y = FX_Mul(scale.y, FX32(5));
        lyingBoxRight.halfWidth = FX_Mul(scale.x, FX32(14));
        lyingBoxRight.halfHeight = FX_Mul(scale.y, FX32(4));
        standingBox.x = FX_Mul(scale.x, FX32(1));
        standingBox.y = FX_Mul(scale.y, FX32(23));
        standingBox.halfWidth = FX_Mul(scale.x, FX32(14));
        standingBox.halfHeight = FX_Mul(scale.y, FX32(23));
        rotationTranslation.x = 0;
        rotationTranslation.y = 0;
        renderOffset.x = 0;
        renderOffset.y = 0;
    }
    activeCollider.init(this, acConfig, LAYER_FRONT);
    setBox(standingBox);
    activeCollider.link();
    alpha = 255;
    fogFlag = false;
    unk49C = 255;
    activeSize.x = 192;
    activeSize.y = 32;
    renderSize.x = 192;
    renderSize.y = 32;
    direction = getHorizontalDirectionToPlayer(position);
    velocity.x = walkVelocities[direction];
    velocity.y = 0;
    velocity.z = 0;
    targetVelocity.x = FX32(4);
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    accelV = GRAVITY;
    walkTimer = 0;
    running = false;
    if (!still) {
        collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
        rotation.y = directionalRotationY[direction];
        switchState(walkIdleFunction);
    } else {
        collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
        rotation.y = 0;
        velocity.x = 0;
        switchState(stillIdleFunction);
    }
    return true;
}

bool Whomp::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool Whomp::breakState()
{
    if (updateStep == 0) {
        updateStep++;
        breakTimer = 0;
    } else if (updateStep != -1) {
        breakTimer++;
        if (breakTimer < 4)
            spawnCoin();
        else
            destroy(true);
    }
    return true;
}

bool Whomp::stillRaiseState()
{
    if (updateStep == 0) {
        updateStep++;
        rotation.y = 0;
        model.init(ANIMATION_RAISE, FrameCtrl::ONCE, FX32(0.5), 0);
        activeCollider.collisionState |= ActiveCollider::DISABLED;
    } else if (updateStep != -1) {
        moveOnGround();
        raise();
        if (model.finished() && rotation.x == 0)
            switchState(stillIdleFunction);
        renderOffset.y = rotation.x << 1;
        model.update();
    }
    return true;
}

bool Whomp::stillLandState()
{
    if (updateStep == 0) {
        updateStep++;
        landTimer = LIE_TIME;
        shakeState = 0;
        shakeTimer = 0;
        setBox(lyingBoxRight);
    } else if (updateStep != -1) {
        checkPlayerCollisionDamage();
        moveOnGround();
        if (landTimer != 0) {
            if (shake())
                rotation.y += shakeVelocities[shakeState];
        } else {
            switchState(stillRaiseFunction);
        }
        model.update();
    }
    return true;
}

bool Whomp::stillFallState()
{
    if (updateStep == 0) {
        updateStep++;
        landing = false;
        accelV = GRAVITY;
        setBox(standingBox);
    } else if (updateStep != -1) {
        if (!landing)
            stillCheckPlayerCollision();
        else
            checkPlayerCollisionDamage();
        moveOnGround();
        rotation.x += FALL_ROTATION;
        if (rotation.x >= 0x3000) {
            landing = true;
            activeCollider.collisionState &= ~ActiveCollider::DISABLED;
            setBox(lyingBoxRight);
        }
        if (rotation.x >= LYING_ROTATION) {
            rotation.x = LYING_ROTATION;
            switchState(stillLandFunction);
            createLandParticles();
            ViewShaker::start(SHAKE_WHOMP, viewID);
            SND::playSFX(SFX_WHOMP_LAND, &position);
        }
        renderOffset.y = FX_Mul(rotation.x, scale.y);
        model.update();
    }
    return true;
}

bool Whomp::stillJumpState()
{
    if (updateStep == 0) {
        updateStep++;
        jump();
    } else if (updateStep != -1) {
        if (hasJumped())
            switchState(stillFallFunction);
        model.update();
    }
    return true;
}

bool Whomp::stillIdleState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_STAND, FrameCtrl::ONCE, FX32(0.5), 0);
        activeCollider.collisionState |= ActiveCollider::DISABLED;
    } else if (updateStep != -1) {
        moveOnGround();
        if (checkPlayersInRange(FX32(72)))
            switchState(stillJumpFunction);
    }
    return true;
}

bool Whomp::walkRaiseState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_RAISE, FrameCtrl::ONCE, FX32(0.5), 0);
        landTimer = 0;
    } else if (updateStep != -1) {
        if (landTimer != 0)
            walkCheckPlayerCollision();
        moveOnGround();
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        raise();
        if (landTimer == 0 && rotation.x < 0x2000) {
            landTimer++;
            setBox(standingBox);
        }
        if (model.finished() && rotation.x == 0)
            switchState(walkIdleFunction);
        if (!large)
            renderOffset.y = rotation.x;
        model.update();
    }
    return true;
}

bool Whomp::walkLandState()
{
    if (updateStep == 0) {
        updateStep++;
        landTimer = LIE_TIME;
        shakeState = 0;
        shakeTimer = 0;
        landShakeRotation = 0;
    } else if (updateStep != -1) {
        checkPlayerCollisionDamage();
        moveOnGround();
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        if (landTimer != 0) {
            if (shake())
                landShakeRotation += shakeVelocities[shakeState];
        } else {
            landShakeRotation = 0;
            switchState(walkRaiseFunction);
        }
        model.update();
    }
    return true;
}

bool Whomp::walkFallState()
{
    if (updateStep == 0) {
        updateStep++;
        accelV = GRAVITY;
        velocity.x = 0;
        landTimer = 0;
        landing = false;
    } else if (updateStep != -1) {
        if (landTimer != 0)
            checkPlayerCollisionDamage();
        else
            walkCheckPlayerCollision();
        moveOnGround();
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        rotation.x += FALL_ROTATION;
        if (landTimer == 0 && rotation.x >= 0x3000) {
            landing = true;
            landTimer = 1;
            setBox(rotation.y > 0 ? lyingBoxRight : lyingBoxLeft);
        }
        if (rotation.x >= LYING_ROTATION) {
            rotation.x = LYING_ROTATION;
            switchState(walkLandFunction);
            createLandParticles();
            SND::playSFX(SFX_WHOMP_LAND, &position);
        }
        if (!large)
            renderOffset.y = -rotation.x;
        model.update();
    }
    return true;
}

bool Whomp::walkJumpState()
{
    if (updateStep == 0) {
        updateStep++;
        jump();
    } else if (updateStep != -1) {
        if (hasJumped())
            switchState(walkFallFunction);
        model.update();
    }
    return true;
}

bool Whomp::walkRunState()
{
    if (updateStep == 0) {
        updateStep++;
        model.setSpeed(FX32(2));
        velocity.x = runVelocities[direction];
        running = false;
    } else if (updateStep != -1) {
        walkCheckPlayerCollision();
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
            velocity.y = 0;
        else
            position.x = lastPosition.x;
        if (noTileBelow(bottomSensor)) {
            position.x = lastPosition.x;
            switchState(walkTurnFunction);
        }
        if (collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT) != CollisionMgr::NOTHING)
            switchState(walkTurnFunction);
        if (checkPlayersInRange(attackRanges[!still && large]))
            switchState(walkJumpFunction);
        updateWalkingSound();
        model.update();
    }
    return true;
}

bool Whomp::walkTurnState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        direction ^= 1;
        model.setSpeed(FX32(0.5));
    } else if (updateStep != -1) {
        walkCheckPlayerCollision();
        moveOnGround();
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        if (rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity)) {
            if (running)
                switchState(walkRunFunction);
            else
                switchState(walkIdleFunction);
        }
        updateWalkingSound();
        model.update();
    }
    return true;
}

bool Whomp::walkIdleState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_WALK, FrameCtrl::LOOPING, FX32(0.5), 0);
        velocity.x = walkVelocities[direction];
        velocity.y = 0;
        velocity.z = 0;
        running = false;
    } else if (updateStep != -1) {
        walkCheckPlayerCollision();
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
            velocity.y = 0;
        else
            position.x = lastPosition.x;
        if (noTileBelow(bottomSensor)) {
            position.x = lastPosition.x;
            switchState(walkTurnFunction);
        }
        if (collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT) != CollisionMgr::NOTHING)
            switchState(walkTurnFunction);
        walkTimer++;
        if (walkTimer >= WALK_TIME) {
            switchState(walkTurnFunction);
            walkTimer = 0;
        }
        if (checkPlayersInRange(FX32(128))) {
            if (direction == getHorizontalDirectionToPlayer(position)) {
                if (isInState(walkIdleFunction))
                    switchState(walkRunFunction);
            } else if (isInState(walkIdleFunction)) {
                switchState(walkTurnFunction);
                running = true;
            }
        }
        updateWalkingSound();
        model.update();
    }
    return true;
}

bool Whomp::noTileBelow(const CollisionMgr::PointSensor& sensor) const
{
    fx32 x = position.x + sensor.x + tileOffsets[direction];
    return CollisionMgr::getTileType(x, position.y + sensor.y - FX32(4)) == TILE_EMPTY;
}

void Whomp::updateWalkingSound()
{
    if (isInState(walkRunFunction)) {
        if (cooldownA != 0)
            return;
        s32 frame = model.getFrame() + 1;
        if (frame == 4 || frame == 5 || frame == 34 || frame == 35) {
            cooldownA = 3;
            SND::playSFX(SFX_WHOMP_STEP, &position);
        }
    } else if (cooldownA == 0) {
        s32 frame = model.getFrame() + 1;
        if (frame == 4 || frame == 34) {
            cooldownA = 2;
            SND::playSFX(SFX_WHOMP_STEP, &position);
        }
    }
}

bool Whomp::checkPlayerCollisionDamage()
{
    if (!landing)
        return false;
    if (simplePlayerCollisionResult & 1 && playerCollidedDamage(0))
        return true;
    if (simplePlayerCollisionResult & 2 && playerCollidedDamage(1))
        return true;
    return false;
}

bool Whomp::playerCollidedDamage(u8 playerID)
{
    u32 sides = updateSolidActiveCollider(0, SOLID_NOT_BELOW, playerID);
    Player& player = *simplePlayerCollision[playerID].player;
    if (player.isStarman()) {
        doBreak(playerID);
    } else if (player.isMega()) {
        doBreak(playerID);
        Game::addMegaDestructionScore(playerID, 10);
    } else {
        if (sides & SOLID_ABOVE) {
            if (player.actionFlag & Player::ACTION_GROUND_POUNDING) {
                doBreak(playerID);
                return true;
            }
            player.actionFlag |= Player::ACTION_CLIPPED;
            return false;
        }
        if (!isInState(stillLandFunction) && !isInState(walkLandFunction) && sides & SOLID_BELOW)
            player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
        if (isInState(stillFallFunction) || isInState(walkFallFunction))
            player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
    }
    return false;
}

void Whomp::onMegaWalkShockwave()
{
}

bool Whomp::stillCheckPlayerCollision()
{
    if (simplePlayerCollisionResult & 1)
        playerCollided(0);
    if (simplePlayerCollisionResult & 2)
        playerCollided(1);
    return false;
}

bool Whomp::walkCheckPlayerCollision()
{
    if (simplePlayerCollisionResult & 1)
        playerCollided(0);
    if (simplePlayerCollisionResult & 2)
        playerCollided(1);
    if (activeCollider.collidedGroups & AC_BIT(GROUP_ENTITY)) {
        fx32 distance = activeCollider.intersectionDistX[GROUP_ENTITY];
        bool ahead = (direction == LEFT && distance > 0) || (direction == RIGHT && distance < 0);
        if (ahead && !isInState(walkTurnFunction)) {
            switchState(walkTurnFunction);
            return true;
        }
    }
    return false;
}

bool Whomp::playerCollided(u8 playerID)
{
    Player& player = *simplePlayerCollision[playerID].player;
    if (player.isStarman()) {
        doBreak(playerID);
    } else if (player.isMega()) {
        doBreak(playerID);
        Game::addMegaDestructionScore(playerID, 10);
    } else if (!isInState(walkRaiseFunction) && player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT)) {
        if (isInState(walkIdleFunction) || isInState(walkTurnFunction) || isInState(walkRunFunction)
                || isInState(walkJumpFunction)) {
            direction = getHorizontalDirectionToPlayer(position);
            if (isInState(walkTurnFunction))
                switchState(walkIdleFunction);
            rotation.y = directionalRotationY[direction];
        }
    }
    return false;
}

void Whomp::doBreak(u8 playerID)
{
    Vec3 middle(position);
    middle.x += activeCollider.config.rect.x;
    middle.y += activeCollider.config.rect.y;
    if (!large) {
        Particle::Handler::createParticle(5, middle);
        Particle::Handler::createParticle(6, middle);
        Particle::Handler::createParticle(7, middle);
        Particle::Handler::createParticle(8, middle);
    } else {
        Particle::Handler::createParticle(1, middle);
        Particle::Handler::createParticle(2, middle);
        Particle::Handler::createParticle(3, middle);
        Particle::Handler::createParticle(4, middle);
    }
    spawnCoin();
    getScorePointsRegular(1, 0, FX32(24), playerID);
    SND::playSFX(SFX_WHOMP_BREAK, &position);
    switchState(breakFunction);
    visible = false;
    activeCollider.unlink();
}

void Whomp::createLandParticles()
{
    Vec3 place(position);
    place.x += activeCollider.config.rect.x;
    place.z = FX32(512);
    if (!large) {
        Particle::Handler::createParticle(9, place);
        Particle::Handler::createParticle(10, place);
        Particle::Handler::createParticle(11, place);
    } else {
        Particle::Handler::createParticle(0x1E, place);
        Particle::Handler::createParticle(0x1F, place);
        Particle::Handler::createParticle(0x20, place);
    }
}

void Whomp::updateState()
{
    if (updateFunction == NULL)
        switchState(walkIdleFunction);
    (this->**updateFunction)();
}

bool Whomp::switchState(const StateFunction& function)
{
    if (updateFunction != &function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = &function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool Whomp::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* Whomp::construct()
{
    return new Whomp;
}

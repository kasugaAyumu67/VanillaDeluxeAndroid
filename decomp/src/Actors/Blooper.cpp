// ov025
#include "Actors/Blooper.hpp"
#include "Actors/BabyBlooper.hpp"
#include "Actors/Coin.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x50B,
    FILE_MODEL = 0x50C
};

enum {                                      // animations
    ANIMATION_SWIM,
    ANIMATION_SINK,
    ANIMATION_GROUND
};

enum { COIN = 0x42 };                       // the object

enum {
    FIRST_BABY_TIME = 63,
    BABY_TIME = 128,
    SCATTER_TIME = 64
};

#define SWIM_SPEED FX32(2.25)
#define SINK_VELOCITY FX32(-0.5)
#define DEFEATED_GRAVITY FX32(-0.1875)

const CollisionMgr::PointSensor Blooper::topSensor(CollisionMgr::SENSOR_POINT, 0, FX32(8));
const CollisionMgr::PointSensor Blooper::bottomSensor(CollisionMgr::SENSOR_POINT, 0, FX32(-8));
const CollisionMgr::PointSensor Blooper::sideSensor(CollisionMgr::SENSOR_POINT, FX32(8), 0);
const fx32 Blooper::halfHeights[BODY_COUNT] = { FX32(8), FX32(4), FX32(4), FX32(4), FX32(4) };
const fx32 Blooper::halfWidths[BODY_COUNT] = { FX32(8), FX32(4), FX32(4), FX32(4), FX32(4) };
const AcConfig Blooper::defaultAcConfig = {
    { 0, 0, FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, activeCallback
};

const ActorProfile Blooper::nannyProfile = { constructNanny, NANNY, 0xA7, loadResources };
const ActorProfile Blooper::scatteringNannyProfile = {
    constructScatteringNanny, SCATTERING_NANNY, 0xA8, loadResources
};
const ActorProfile Blooper::profile = { Blooper::construct, BLOOPER, 0xA6, Blooper::loadResources };

inline void Blooper::setTargetVelocity(fx32 x, fx32 y)
{
    targetVelocity.x = x;
    targetVelocity.y = y;
    targetVelocity.z = 0;
}

inline void Blooper::setBodyConfig(u32 body)
{
    acConfig = defaultAcConfig;
    acConfig.rect.halfWidth = halfWidths[body];
    acConfig.rect.halfHeight = halfHeights[body];
}

inline void Blooper::linkCollider(u32 body)
{
    colliders[body].init(this, acConfig, LAYER_FRONT);
    colliders[body].sharedData = body;
    colliders[body].link();
}

inline u8 Blooper::useAllBodies()
{
    u8 count = bodyCount;
    bodyCount = BODY_COUNT;
    return count;
}

inline void Blooper::unlinkColliders()
{
    for (s32 i = 0; i < bodyCount; i++)
        colliders[i].unlink();
}

inline void Blooper::addBaby()
{
    setBodyConfig(bodyCount);
    linkCollider(bodyCount);
    bodyCount++;
}

// It is alone again, and the babies that are left become actors of their own.
inline void Blooper::leaveBabies()
{
    goneBabies = destroyedBodies;
    babiesToScatter = 0;
    scatterPosition = bodyPositions[0];
    for (s32 i = 1; i < BODY_COUNT; i++) {
        if ((goneBabies & 1 << i) == 0)
            babiesToScatter++;
        colliders[i].unlink();
    }
    bodyCount = 1;
    destroyedBodies = 0;
}

inline void Blooper::scatterBabies()
{
    fx32 babyScale = FX32(0.5);
    babiesToScatter--;
    for (s32 i = 1; i < BODY_COUNT; i++) {
        if ((goneBabies & 1 << i) != 0)
            continue;
        goneBabies |= 1 << i;
        spawnActor(BabyBlooper::BABY_BLOOPER, (i - 1) | BabyBlooper::SETTING_TIME, &scatterPosition, NULL, &babyScale,
            NULL);
    }
}

inline bool Blooper::destroyHitBaby()
{
    if (hitBody == 0)
        return false;
    colliders[hitBody].unlink();
    destroyedBodies |= 1 << hitBody;
    Particle::Handler::createSmokePuff(bodyPositions[hitBody]);
    SND::playSFX(SFX_HIT, &bodyPositions[hitBody]);
    return true;
}

void Blooper::onBlockHit() {}

bool Blooper::updateDefeated()
{
    updateVerticalVelocity();
    applyMovement();
    updateBodies();
    updateLiquids(DEFEATED_GRAVITY);
    destroyInactive(0);
    return true;
}

void Blooper::onMegaKicked()
{
    if (!destroyHitBaby())
        StageEntity::onMegaKicked();
}

void Blooper::onMegaHit()
{
    if (!destroyHitBaby())
        StageEntity::onMegaHit();
}

void Blooper::onFireballHit()
{
    if (hitBody != 0) {
        Vec3 place(bodyPositions[hitBody]);
        Actor* coin = spawnActor(COIN, Coin::TYPE_JUMPING_UP, &place, NULL, NULL, NULL);
        if (coin != NULL)
            coin->position.x -= FX32(8);
        destroyHitBaby();
        return;
    }
    StageEntity::onFireballHit();
}

void Blooper::onStarmanHit()
{
    if (!destroyHitBaby())
        StageEntity::onStarmanHit();
}

void Blooper::onEntityHit()
{
    if (!destroyHitBaby())
        StageEntity::onEntityHit();
}

void Blooper::defeatMega(fx32 velocityX, fx32 velocityY, fx32 accelY)
{
    defeat(velocityX, velocityY, accelY, 0);
    SND::playSFX(SFX_MEGA_HIT, &position);
}

void Blooper::defeat(fx32, fx32 velocityY, fx32 accelY, u8 arg)
{
    unlinkColliders();
    StageEntity::defeat(0, velocityY, accelY, arg);
    scatterTimer = 0;
    targetVelocity.y = FX32(-4);
    accelV = DEFEATED_GRAVITY;
    rotation.y = 0;
    rotation.x = -0x8000;
}

// Notes which body was hit, for the functions above. They get called later in the frame.
void Blooper::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    u32 body = self.sharedData;
    Blooper& blooper = *(Blooper*)self.owner;
    StageActor& actor = *other.owner;
    self.collisionState |= ActiveCollider::DONE;
    if (actor.actorType == ACTOR_PLAYER) {
        Player& player = (Player&)actor;
        if (isBelowCamera(blooper.position.y, self, player.linkedPlayerID))
            return;
        if (player.isMega() && blooper.setMegaCollision(player)) {
            blooper.hitBody = body;
            return;
        }
        if (Game::playerStarmanTimer[player.linkedPlayerID] != 0 && blooper.setStarmanCollision(player)) {
            blooper.hitBody = body;
            return;
        }
        if (player.getShellState() == SHELL_SLIDING) {
            if (blooper.setBlueShellCollision(player)) {
                blooper.hitBody = body;
                return;
            }
        } else if (player.getShellState() == SHELL_IDLE) {
            return;
        }
        if (other.config.group == GROUP_PLAYER_SPECIAL) {
            blooper.hitBody = body;
            return;
        }
        player.dealDamage(blooper, 0, FX32(4), DAMAGE_HIT);
    } else if (actor.actorType == ACTOR_STAGE_ENTITY) {
        if (other.config.attack == ATTACK_ENTITY)
            blooper.hitBody = body;
    } else {
        if (other.config.attack == ATTACK_FIREBALL)
            blooper.hitBody = body;
    }
}

s32 Blooper::onDestroy()
{
    unlinkColliders();
    return true;
}

void Blooper::onCleanupResources() {}

s32 Blooper::onRender()
{
    Vec3 place;
    Vec3 size;
    for (s32 i = 0; i < bodyCount; i++) {
        if (isGone(i))
            continue;
        place = bodyPositions[i];
        Vec3s angles(rotation);
        wrapPosition(place, &angles, true);
        MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
        MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
        models[i].matrix = Game::modelMatrix;
        if (i == 0) {
            applyFireballWiggle();
            size = wiggleScale;
        } else {
            size.x = scale.x >> 1;
            size.y = scale.y >> 1;
            size.z = scale.z >> 1;
        }
        if (scatterTimer != 0) {
            NNS_G3dMdlSetMdlPolygonModeAll(models[i].data, GX_POLYGONMODE_TOON);
            models[i].render(&size);
            NNS_G3dMdlSetMdlPolygonModeAll(models[i].data, GX_POLYGONMODE_MODULATE);
        } else {
            models[i].render(&size);
        }
    }
    return true;
}

bool Blooper::updateMain()
{
    if (visible) {
        if ((Game::actorTimer & 0x20) != 0)
            scale.y += FX32(0.0078125);
        else
            scale.y -= FX32(0.0078125);
        if (id == SCATTERING_NANNY) {
            if (scatterTimer != 0) {
                scatterTimer--;
                if (scatterTimer == 0)
                    leaveBabies();
            } else {
                babyTimer--;
                if (babyTimer == 0) {
                    babyTimer = BABY_TIME;
                    if (bodyCount == BODY_COUNT)
                        scatterTimer = SCATTER_TIME;
                    else
                        addBaby();
                }
            }
            if (babiesToScatter != 0)
                scatterBabies();
        }
    }
    updateState(NULL);
    updateBodies();
    destroyInactive(0);
    return true;
}

void Blooper::updateBodies()
{
    u8 count;
    if (id == SCATTERING_NANNY)
        count = useAllBodies();
    moveBodies();
    advanceIndices();
    if (id == SCATTERING_NANNY)
        bodyCount = count;
}

void Blooper::moveBodies()
{
    positionHistory[positionIndices[0]] = position;
    animationHistory[animationIndices[0]] = models[0].animID;
    frameHistory[animationIndices[0]] = models[0].frameController.currentFrame;
    for (s32 i = 0; i < bodyCount; i++) {
        colliders[i].clearCollision();
        bodyPositions[i] = positionHistory[positionIndices[i]];
        bodyAnimations[i] = animationHistory[animationIndices[i]];
        bodyFrames[i] = frameHistory[animationIndices[i]];
        colliders[i].config.rect.x = bodyPositions[i].x - bodyPositions[0].x;
        colliders[i].config.rect.y = bodyPositions[i].y - bodyPositions[0].y;
        models[i].init(bodyAnimations[i], FrameCtrl::ONCE, FX32(0.5), 0);
        models[i].frameController.currentFrame = bodyFrames[i];
    }
}

void Blooper::advanceIndices()
{
    for (s32 i = 0; i < bodyCount; i++) {
        if (++positionIndices[i] >= HISTORY_LENGTH)
            positionIndices[i] = 0;
        if (++animationIndices[i] >= HISTORY_LENGTH)
            animationIndices[i] = 0;
        if (++rotationIndices[i] >= HISTORY_LENGTH)
            rotationIndices[i] = 0;
    }
}

s32 Blooper::onCreate()
{
    bodyCount = id == BLOOPER ? 1 : BODY_COUNT;
    if (!prepareResourcesSafe(id == BLOOPER ? 0x60 : 0xE0, Memory::gameHeapPtr))
        return 0;
    if (id == SCATTERING_NANNY)
        bodyCount = 3;
    if (Stage::eventData[0] != 0 && !(Stage::spawningEvents & Stage::events))
        visible = false;
    initBodies();
    updateBodies();
    if (visible)
        switchState(&Blooper::sinkState, NULL);
    else
        switchState(&Blooper::appearState, NULL);
    return 1;
}

void Blooper::initBodies()
{
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    centerOffset.x = 0;
    centerOffset.y = FX32(6);
    centerOffset.z = 0;
    accelH = FX32(0.125);
    accelV = FX32(0.125);
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    setTargetVelocity(0, 0);
    for (s32 i = 0; i < HISTORY_LENGTH; i++)
        positionHistory[i] = position;
    for (s32 i = 0; i < HISTORY_LENGTH; i++) {
        animationHistory[i] = ANIMATION_SINK;
        frameHistory[i] = 0;
    }
    for (s32 i = 0; i < HISTORY_LENGTH; i++)
        rotationHistory[i] = rotation.z;
    if (visible)
        initColliders();

    u8 count;
    if (id == SCATTERING_NANNY)
        count = useAllBodies();
    for (s32 i = 0; i < bodyCount; i++) {
        if (i == 0) {
            positionIndices[i] = 0;
            animationIndices[i] = 0;
            rotationIndices[i] = 0;
        } else {
            positionIndices[i] = HISTORY_LENGTH - i * BABY_DELAY;
            animationIndices[i] = HISTORY_LENGTH - i * BABY_DELAY;
            rotationIndices[i] = HISTORY_LENGTH - i * BABY_DELAY;
        }
    }
    if (id == SCATTERING_NANNY)
        bodyCount = count;
    swimCount = 0;
    babiesToScatter = 0;
    babyTimer = FIRST_BABY_TIME;
}

void Blooper::initColliders()
{
    for (s32 i = 0; i < bodyCount; i++) {
        setBodyConfig(i);
        if (i != 0) {
            acConfig.group = GROUP_CHASER;
            acConfig.detectGroups |= AC_BIT(GROUP_ENTITY);
        }
        linkCollider(i);
    }
}

bool Blooper::swimState(void*)
{
    if (updateStep == 0) {
        swimCount++;
        models[0].init(ANIMATION_SWIM, FrameCtrl::ONCE, FX32(0.5), 0);
        s32 dx;
        Player& player = *getClosestPlayer(&dx, NULL);
        if ((settings & SETTING_FOLLOWS_PLAYER) != 0) {
            direction = player.direction;
        } else if (swimCount <= 2) {
            direction = getDirectionOf(dx);
        } else {
            swimCount = 0;
            direction = Net::getRandomBelow(2);
        }
        targetVelocity.x = unitDirection[direction] * SWIM_SPEED;
        targetVelocity.y = SWIM_SPEED;
        updateStep++;
    } else if (updateStep != -1) {
        if (scatterTimer != 0) {
            models[0].update();
            return true;
        }
        updateHorizontalVelocity();
        approachVelocityY();
        applyVelocity();
        collisionMgr.updateTopSensor(CollisionMgr::NOTHING);
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        if (velocity.y <= 0 && targetVelocity.y == SINK_VELOCITY) {
            switchState(&Blooper::sinkState, NULL);
            return true;
        }
        if (velocity.y == SWIM_SPEED)
            setTargetVelocity(0, SINK_VELOCITY);
        models[0].update();
    }
    return true;
}

bool Blooper::sinkState(void*)
{
    if (updateStep == 0) {
        models[0].init(ANIMATION_SINK, FrameCtrl::ONCE, FX32(0.5), 0);
        setTargetVelocity(0, SINK_VELOCITY);
        sinkTimer = 18;
        onGround = 0;
        groundTimer = 32;
        updateStep++;
    } else if (updateStep != -1) {
        if (scatterTimer != 0) {
            models[0].update();
            return true;
        }
        updateHorizontalVelocity();
        approachVelocityY();
        applyVelocity();
        if (collisionMgr.updateBottomSensor(false) != CollisionMgr::NOTHING && !onGround)
            models[0].init(ANIMATION_GROUND, FrameCtrl::ONCE, FX32(0.5), 0);
        onGround = collisionMgr.collisionResult & CollisionMgr::GROUND_ANY;
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        if (velocity.x == 0 && velocity.y == SINK_VELOCITY) {
            if (sinkTimer != 0) {
                sinkTimer--;
            } else {
                if (onGround)
                    countDown(groundTimer);
                else
                    groundTimer = 32;
                s32 dy;
                Vec3 head = getClosestPlayer(NULL, &dy)->getHeadPosition();
                if ((MATH_ABS(dy) < 48 && onGround && groundTimer == 0) || position.y < head.y + FX32(16)) {
                    switchState(&Blooper::swimState, NULL);
                    return true;
                }
            }
        }
        models[0].update();
    }
    return true;
}

bool Blooper::appearState(void*)
{
    if (updateStep == 0) {
        models[0].init(ANIMATION_SINK, FrameCtrl::ONCE, FX32(0.5), 0);
        scale.x = 0;
        scale.y = 0;
        scale.z = 0;
        appearScale = 0;
        updateStep++;
    } else if (updateStep != -1) {
        if (Stage::events & eventMask) {
            if (!visible) {
                visible = true;
                Vec3 place(getCenterX(), getCenterY(), FX32(512));
                Particle::Handler::createBigSmokePuff(place);
            }
            appearScale += FX32(0.0625);
            if (appearScale >= FX32(1)) {
                appearScale = FX32(1);
                scale.x = appearScale;
                scale.y = appearScale;
                scale.z = appearScale;
                initColliders();
                switchState(&Blooper::sinkState, NULL);
                return true;
            }
            scale.x = appearScale;
            scale.y = appearScale;
            scale.z = appearScale;
        }
        models[0].update();
    }
    return true;
}

bool Blooper::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool Blooper::switchState(StateFunction function, void* arg)
{
    if (updateFunction != function) {
        if (isSet(updateFunction)) {
            updateStep = -1;
            (this->*updateFunction)(arg);
        }
        updateFunction = function;
        updateStep = 0;
        (this->*updateFunction)(arg);
    }
    return true;
}

bool Blooper::onPrepareResources()
{
    for (s32 i = 0; i < bodyCount; i++) {
        void* modelFile = FS::Cache::getFile(FILE_MODEL);
        if (!models[i].create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
            return false;
    }
    return true;
}

bool Blooper::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

void Blooper::approachVelocityY()
{
    fx32 speed = velocity.y;
    if (speed < targetVelocity.y) {
        speed += accelV;
        if (speed > targetVelocity.y)
            speed = targetVelocity.y;
    } else if (speed > targetVelocity.y) {
        speed -= accelV;
        if (speed < targetVelocity.y)
            speed = targetVelocity.y;
    }
    velocity.y = speed;
}

Object* Blooper::constructScatteringNanny()
{
    return new Blooper;
}

Object* Blooper::constructNanny()
{
    return new Blooper;
}

Object* Blooper::construct()
{
    return new Blooper;
}

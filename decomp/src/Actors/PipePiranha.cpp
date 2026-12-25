// ov032
#include "Actors/PipePiranha.hpp"
#include "Actors/Coin.hpp"
#include "Game/Fireball.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = FS_EXT_FILE_ID(0x5F0, 0xC711),
    FILE_MODEL = FS_EXT_FILE_ID(0x5F1, 0xC712)
};

enum {
    SFX_PIRANHA_BITE = 0x78,
    SFX_PIRANHA_HIT = 0x7B
};

enum { OBJECT_COIN = 0x42 };

enum { ANIMATION_BITE };

enum { NODE_NECK = 6 };

enum {                                      // frames
    PIPE_TIME = 32,                         // to come out or go in
    REST_TIME = 56,                         // while a player goes through a pipe
    SIDEWAYS_ATTACK_TIME = 56
};

// Pixels to the side.
#define SAFE_DISTANCE 28                    // it doesn't come out at a player on its pipe
#define NEAR_DISTANCE 80

#define FIREBALL_SIZE 0x1E99                // nothing uses it

const s16 PipePiranha::attackDurations[2] = { 48, 96 };
const s16 PipePiranha::rotationYSteps[2] = { 0x600, -0x600 };
const s16 PipePiranha::rotationsY[2] = { 0x4000, -0x4000 };
const s16 PipePiranha::rotationsZ[PIPE_DIRECTION_COUNT] = { 0, -0x8000, -0x4000, 0x4000 };
const u32 PipePiranha::idleAnimationIDs[2] = { 1, 3 };
const fx32 PipePiranha::pipeVelocities[2] = { FX32(1), FX32(-1) };
const VecFx32 PipePiranha::mouthOffset = { 0, FX32(12), 0 };
const fx32 PipePiranha::exitOffsetsX[PIPE_DIRECTION_COUNT] = { 0, 0, FX32(40), FX32(-40) };
const fx32 PipePiranha::exitOffsetsY[PIPE_DIRECTION_COUNT] = { FX32(32), FX32(-48), FX32(-8), FX32(-8) };
const fx32 PipePiranha::headHitboxOffsetsX[PIPE_DIRECTION_COUNT] = { 0, 0, FX32(8), FX32(-8) };
const fx32 PipePiranha::coinVelocitiesX[PIPE_DIRECTION_COUNT] = { 0, 0, FX32(1), FX32(-1) };
const fx32 PipePiranha::headHitboxOffsetsY[PIPE_DIRECTION_COUNT] = { 0, FX32(-16), FX32(-8), FX32(-8) };
const fx32 PipePiranha::centerOffsetsY[PIPE_DIRECTION_COUNT] = { FX32(16), FX32(-16), 0, 0 };
const fx32 PipePiranha::pipeOffsetsX[PIPE_DIRECTION_COUNT] = { 0, 0, FX32(24), FX32(-24) };
const fx32 PipePiranha::pipeOffsetsY[PIPE_DIRECTION_COUNT] = { FX32(24), FX32(-24), 0, 0 };
const fx32 PipePiranha::centerOffsetsX[PIPE_DIRECTION_COUNT] = { 0, 0, FX32(16), FX32(-16) };
const fx32 PipePiranha::coinVelocitiesY[PIPE_DIRECTION_COUNT] = { FX32(1.5), 0, 0, 0 };
const AcConfig PipePiranha::acConfig = {
    { 0, FX32(8), FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, AC_OPTION_2, damagePlayerCallback
};
const s16 PipePiranha::neckTargetAngles[PIPE_DIRECTION_COUNT][2][2] = {
    { { 0x2000, 0x6000 }, { 0x3000, 0x5000 } }, { { 0x6000, 0x2000 }, { 0x5000, 0x3000 } },
    { { 0x2000, 0x2000 }, { 0x1000, 0x1000 } }, { { 0x2000, 0x2000 }, { 0x1000, 0x1000 } }
};

const ActorProfile PiranhaUp::profile = { PiranhaUp::construct, PIRANHA_UP, 0x1F, PiranhaUp::loadResources };
const ActorProfile PiranhaDown::profile = { PiranhaDown::construct, PIRANHA_DOWN, 0x20, PiranhaDown::loadResources };
const ActorProfile PiranhaRight::profile = {
    PiranhaRight::construct, PIRANHA_RIGHT, 0x21, PiranhaRight::loadResources
};
const ActorProfile PiranhaLeft::profile = { PiranhaLeft::construct, PIRANHA_LEFT, 0x22, PiranhaLeft::loadResources };

// Two of the four models are turned so that left and right are swapped.
static inline bool isMirrored(u8 pipeDirection)
{
    return pipeDirection == PipePiranha::PIPE_DOWN || pipeDirection == PipePiranha::PIPE_RIGHT;
}

inline void PipePiranha::setPipeVelocity(bool outwards)
{
    fx32 speed = pipeVelocities[pipeDirection & PIPE_BACKWARDS];
    if (!outwards)
        speed = -speed;
    if (pipeDirection & PIPE_SIDEWAYS) {
        velocity.x = speed;
        velocity.y = 0;
        velocity.z = 0;
        targetVelocity.x = speed;
        targetVelocity.y = 0;
        targetVelocity.z = 0;
    } else {
        velocity.x = 0;
        velocity.y = speed;
        velocity.z = 0;
        targetVelocity.x = 0;
        targetVelocity.y = speed;
        targetVelocity.z = 0;
    }
}

inline void PipePiranha::playBiteSFX(s32 frame1, s32 frame2, s32 frame3) const
{
    fx32 frame = model.frameController.currentFrame;
    if (frame == frame1 << 12 || frame == frame2 << 12 || frame == frame3 << 12)
        SND::playSFX(SFX_PIRANHA_BITE, &position);
}

inline bool PipePiranha::isFireballTime() const
{
    s16 time = transitCooldown;
    switch ((settings >> SETTING_FIREBALLS_SHIFT) & 3) {
    case ONE_FIREBALL:
        return time == 40;
    case TWO_FIREBALLS:
        return time == 16 || time == 64;
    case THREE_FIREBALLS:
        return time == 8 || time == 48 || time == 88;
    default:
        return time == 16 || time == 27 || time == 38 || time == 49 || time == 60 || time == 71;
    }
}

void PipePiranha::onBlockHit()
{
}

bool PipePiranha::skipRender()
{
    invisibleFlag = false;
    if (StageEntity::skipRender())
        invisibleFlag = true;
    return false;
}

void PipePiranha::spawnCoin()
{
    Vec3 place(exitPosition.x, exitPosition.y, FX32(128));
    Actor* coin = Actor::spawnActor(OBJECT_COIN, Coin::TYPE_JUMPING_UP, &place, NULL, NULL, NULL);
    if (coin != NULL) {
        coin->position.x -= FX32(8);
        coin->velocity.x = coinVelocitiesX[pipeDirection];
        coin->velocity.y = coinVelocitiesY[pipeDirection];
    }
}

void PipePiranha::onBlueShellHit()
{
    Game::getPlayer(linkedPlayerID);
    Vec3 center = getCenter();
    getScorePointsRegular(1, centerOffset.x, centerOffset.y, linkedPlayerID);
    SND::playSFX(SFX_PIRANHA_HIT, &center);
    switchState(&PipePiranha::defeatedState, NULL);
}

void PipePiranha::onMegaHit()
{
    Game::getPlayer(linkedPlayerID);
    Vec3 center = getCenter();
    getScorePointsRegular(1, centerOffset.x, centerOffset.y, linkedPlayerID);
    Game::addMegaDestructionScore(linkedPlayerID, 10);
    SND::playSFX(SFX_MEGA_HIT, &center);
    SND::playSFX(SFX_PIRANHA_HIT, &center);
    switchState(&PipePiranha::defeatedState, NULL);
}

void PipePiranha::onMegaKicked()
{
    onMegaHit();
}

void PipePiranha::onStarmanHit()
{
    Player* player = Game::getPlayer(linkedPlayerID);
    Vec3 center = getCenter();
    getScorePointsRegular(player->cycleStarmanScoreCombo(), centerOffset.x, centerOffset.y, linkedPlayerID);
    SND::playSFX(SFX_PIRANHA_HIT, &center);
    switchState(&PipePiranha::defeatedState, NULL);
}

void PipePiranha::onEntityHit()
{
    switchState(&PipePiranha::defeatedState, NULL);
    SND::playSFX(SFX_PIRANHA_HIT, &position);
}

void PipePiranha::onSpinDrillHit()
{
    Vec3 center = getCenter();
    getScorePointsRegular(1, centerOffset.x, centerOffset.y, linkedPlayerID);
    SND::playSFX(SFX_PIRANHA_HIT, &center);
    switchState(&PipePiranha::defeatedState, NULL);
}

void PipePiranha::onFireballHit()
{
    Vec3 center = getCenter();
    spawnCoin();
    getScorePointsRegular(1, centerOffset.x, centerOffset.y, linkedPlayerID);
    SND::playSFX(SFX_PIRANHA_HIT, &center);
    switchState(&PipePiranha::defeatedState, NULL);
}

s32 PipePiranha::onDestroy()
{
    stemCollider.unlink();
    return true;
}

void PipePiranha::onCleanupResources()
{
}

s32 PipePiranha::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateZ(Game::modelMatrix, angle.z);
    MTX::rotateY(Game::modelMatrix, angle.y);
    model.setSkipped(invisibleFlag);
    model.drawAt(Game::modelMatrix, &scale);
    fetchNeckPosition();
    return true;
}

void PipePiranha::modelCallback(NNSG3dRS* rs)
{
    NNSG3dJntAnmResult* joint = rs->pJntAnmResult;
    s32 node = NNS_G3dRSGetCurrentNodeID(rs);
    const PipePiranha* piranha = (const PipePiranha*)rs->pRenderObj->ptrUser;
    if (node == NODE_NECK) {
        joint->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
        MTX::setRotationX(Game::modelMatrix, piranha->neckRotation);
        MTX::getRotation(Game::modelMatrix, joint->rot);
    }
}

bool PipePiranha::updateMain()
{
    if (CollisionMgr::getTileType(pipePosition.x, pipePosition.y) == 0) {       // the pipe is gone
        destroy(true);
        return true;
    }
    updateState(NULL);
    destroyInactive(0);
    activeCollider.config.rect.x = stemPosition.x - position.x;
    activeCollider.config.rect.y = stemPosition.y - position.y;
    stemCollider.clearCollision();
    return true;
}

s32 PipePiranha::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    if (id == PIRANHA_UP)
        pipeDirection = PIPE_UP;
    else if (id == PIRANHA_DOWN)
        pipeDirection = PIPE_DOWN;
    else if (id == PIRANHA_RIGHT)
        pipeDirection = PIPE_RIGHT;
    else if (id == PIRANHA_LEFT)
        pipeDirection = PIPE_LEFT;
    centerOffset.x = centerOffsetsX[pipeDirection];
    centerOffset.y = centerOffsetsY[pipeDirection];
    centerOffset.z = 0;
    exitPosition.x = position.x + exitOffsetsX[pipeDirection];
    exitPosition.y = position.y + exitOffsetsY[pipeDirection];
    pipePosition.x = position.x + pipeOffsetsX[pipeDirection];
    pipePosition.y = position.y + pipeOffsetsY[pipeDirection];
    firePiranhaFlag = settings & SETTING_FIRE;
    neckRotation = 0;
    model.setCommandCallback(modelCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
    model.setOwner(this);
    position.z = FX32(-256);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    stemCollider.init(this, acConfig, 0);
    stemCollider.config.rect.x = acConfig.rect.x + headHitboxOffsetsX[pipeDirection];
    stemCollider.config.rect.y = acConfig.rect.y + headHitboxOffsetsY[pipeDirection];
    stemCollider.link();
    setDirection();
    rotation.z = rotationsZ[pipeDirection];
    accelV = 0;
    switchState(&PipePiranha::waitState, NULL);
    collisionType &= ~(COLLISION_GROUND_POUND_0 | COLLISION_GROUND_POUND_1);
    return true;
}

bool PipePiranha::defeatedState(void* arg)
{
    if (updateStep == 0) {
        Particle::Handler::createSmokePuff(getCenter());
        activeCollider.unlink();
        stemCollider.unlink();
        destroy(true);
        updateStep++;
    }
    return true;
}

bool PipePiranha::enterPipeState(void* arg)
{
    if (updateStep == 0) {
        model.init(idleAnimationIDs[firePiranhaFlag], FrameCtrl::ONCE, FX32(-1), 0);
        model.setFrame(model.frameController.getFrameCount() - 1);
        setPipeVelocity(false);
        transitCooldown = PIPE_TIME;
        spinDirection ^= 1;
        updateStep++;
    } else if (updateStep != -1) {
        if (transitCooldown != 0) {
            transitCooldown--;
            applyVelocity();
        }
        updateSpinRotation();
        if (firePiranhaFlag)
            Math::lerp(neckRotation, 0, 6, 0x1800);
        model.update();
        playBiteSFX(46, 59, 73);
        if (model.finished()) {
            if (pipeDirection & PIPE_SIDEWAYS)
                position.x = pipeTarget;
            else
                position.y = pipeTarget;
            transitCooldown = attackDurations[firePiranhaFlag];
            switchState(&PipePiranha::waitState, NULL);
        }
    }
    return true;
}

bool PipePiranha::attackState(void* arg)
{
    if (updateStep == 0) {
        if (!firePiranhaFlag)
            model.init(ANIMATION_BITE, FrameCtrl::LOOPING, FX32(1), 0);
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        targetVelocity.x = 0;
        targetVelocity.y = 0;
        targetVelocity.z = 0;
        updateStep++;
    } else if (updateStep != -1) {
        bool turned = updateSpinRotation();
        if (turned) {
            fireballSpawned = false;
            fetchSpinDirection();
        }
        if (firePiranhaFlag)
            updateNeckRotation();
        if (transitCooldown != 0) {
            if (!fireballSpawned)
                transitCooldown--;
            if (firePiranhaFlag && isFireballTime()) {
                if (turned) {
                    spawnFireball();
                    fireballSpawned = true;
                } else if (!fireballSpawned) {
                    transitCooldown++;          // it turns first
                }
            }
        } else if (turned) {
            switchState(&PipePiranha::enterPipeState, NULL);
            return true;
        }
        model.update();
        playBiteSFX(6, 19, 33);
    }
    return true;
}

void PipePiranha::updateNeckRotation()
{
    s32 x, y;
    getClosestPlayer(&x, &y);
    u32 far = x > -NEAR_DISTANCE && x < NEAR_DISTANCE ? 0 : 1;
    if (pipeDirection & PIPE_SIDEWAYS)
        lookDirection = direction;
    else
        lookDirection = getDirectionOf(y);
    Math::lerp(neckRotation, neckTargetAngles[pipeDirection][far][lookDirection], 8, 0x400);
}

void PipePiranha::fetchSpinDirection()
{
    if (pipeDirection & PIPE_SIDEWAYS)
        spinDirection = getVerticalDirectionToPlayer(position);
    else
        spinDirection = getHorizontalDirectionToPlayer(position);
}

bool PipePiranha::leavePipeState(void* arg)
{
    if (updateStep == 0) {
        model.init(idleAnimationIDs[firePiranhaFlag], FrameCtrl::ONCE, FX32(1), 0);
        setPipeVelocity(true);
        transitCooldown = PIPE_TIME;
        setDirection();
        fetchSpinDirection();
        updateStep++;
    } else if (updateStep != -1) {
        if (transitCooldown != 0) {
            transitCooldown--;
            applyVelocity();
        }
        updateSpinRotation();
        if (firePiranhaFlag && model.getFrame() > 8)
            updateNeckRotation();
        model.update();
        playBiteSFX(46, 59, 73);
        if (model.finished()) {
            if (pipeDirection & PIPE_SIDEWAYS && !firePiranhaFlag)
                transitCooldown = SIDEWAYS_ATTACK_TIME;
            else
                transitCooldown = attackDurations[firePiranhaFlag];
            switchState(&PipePiranha::attackState, NULL);
        }
    }
    return true;
}

bool PipePiranha::waitState(void* arg)
{
    if (updateStep == 0) {
        model.init(idleAnimationIDs[firePiranhaFlag], FrameCtrl::ONCE, FX32(1), 0);
        pipeTarget = pipeDirection & PIPE_SIDEWAYS ? position.x : position.y;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        targetVelocity.x = 0;
        targetVelocity.y = 0;
        targetVelocity.z = 0;
        activeCollider.config.detectAttacks &= ~AC_BIT(ATTACK_FIREBALL);
        activeCollider.config.callback = NULL;
        updateStep++;
    } else if (updateStep == -1) {
        activeCollider.config.detectAttacks |= AC_BIT(ATTACK_FIREBALL);
        activeCollider.config.callback = damagePlayerCallback;
    } else {
        s32 distanceX;
        Player* player = getClosestPlayer(&distanceX, NULL);
        if (player->transitioningFlag) {
            transitCooldown = REST_TIME;
            return true;
        }
        if (transitCooldown != 0) {
            transitCooldown--;
            return true;
        }
        player->getHeadPosition();
        if (MATH_ABS(distanceX) < SAFE_DISTANCE && pipeDirection == PIPE_UP)
            return true;
        switchState(&PipePiranha::leavePipeState, NULL);
    }
    return true;
}

void PipePiranha::fetchNeckPosition()
{
    MtxFx43 neck;
    model.getNodeMatrix(NODE_NECK, &neck);
    VecFx32 offset = mouthOffset;
    MTX_MultVec43(&offset, &neck, &mouthPosition);
    offset.x = 0;
    offset.y = FX32(6);
    offset.z = 0;
    MTX_MultVec43(&offset, &neck, &stemPosition);
}

void PipePiranha::spawnFireball()
{
    Vec3 place(mouthPosition);
    u8 way;
    if (pipeDirection & PIPE_SIDEWAYS)
        way = (pipeDirection & PIPE_BACKWARDS) | direction << 1;
    else
        way = direction | lookDirection << 1;
    Vec3 fireballScale(FIREBALL_SIZE, FIREBALL_SIZE, FIREBALL_SIZE);
    Fireballs::spawnPiranhaPlantFireball(place, way, &fireballScale);
}

bool PipePiranha::updateSpinRotation()
{
    u8 way = spinDirection;
    if (isMirrored(pipeDirection))
        way ^= 1;
    s16 target = rotationsY[way];
    rotation.y += rotationYSteps[way];
    if (way != RIGHT ? rotation.y > target : rotation.y < target)
        return false;
    direction = spinDirection;
    rotation.y = target;
    return true;
}

void PipePiranha::setDirection()
{
    if (pipeDirection & PIPE_SIDEWAYS)
        direction = getVerticalDirectionToPlayer(position) ^ 1;
    else
        direction = getHorizontalDirectionToPlayer(position) ^ 1;
    u8 way = direction;
    if (isMirrored(pipeDirection))
        way ^= 1;
    rotation.y = rotationsY[way];
}

void PipePiranha::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&PipePiranha::waitState, NULL);
    (this->*updateFunction)(arg);
}

bool PipePiranha::switchState(StateFunction function, void* arg)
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

bool PipePiranha::onPrepareResources()
{
    void* file = FS::Cache::getFile(FILE_MODEL);
    return model.create(file, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool PipePiranha::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* PiranhaLeft::construct()
{
    return new PipePiranha;
}

Object* PiranhaRight::construct()
{
    return new PipePiranha;
}

Object* PiranhaDown::construct()
{
    return new PipePiranha;
}

Object* PiranhaUp::construct()
{
    return new PipePiranha;
}

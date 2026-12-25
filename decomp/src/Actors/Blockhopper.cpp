// ov069
#include "Actors/Blockhopper.hpp"
#include "Actors/Item.hpp"
#include "Game/Block.hpp"
#include "Game/Game.hpp"
#include "Game/StageItems.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Nitro/G3d.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x50D,
    FILE_BODY_PATTERN = 0x50E,
    FILE_BODY = 0x50F,
    FILE_BLOCK_PATTERN = 0x511,
    FILE_BLOCK = 0x512
};

enum {
    SFX_HIDE = 0xAF,
    SFX_BLOCK_STEP = 0xB0,
    SFX_BLOCK_JUMP = 0xB1,
    SFX_SHIVER = 0xB2
};

enum { PARTICLE_DUST = 0xA0 };
enum { MEGA_SCORE = 10 };

enum {
    STAND_TIME = 8,
    STOMP_COOLDOWN = 1,
    SMALL_POUND_COOLDOWN = 16,              // a small player breaks one block after the other
    HIT_TIME = 48,
    HIDE_DELAY = 8,
    SLEEP_TIME = 24,
    WALK_TIME = 48,                         // and up to 31 more
    LOOK_TIME = 16,
    LOOK_TIME_LANDED = 128,
    LOOK_TIME_UP = 4
};

#define BLOCK_SIZE FX32(16)
#define HOP_SPEED FX32(6)
#define SLEEPING_HOP_SPEED FX32(4)
#define PUSH_SPEED FX32(4)
#define THROW_OFF_SPEED FX32(-2)            // whoever is on it hit the ceiling
#define NEAR_X FX32(80)
#define NEAR_Y FX32(96)

const fx32 Blockhopper::jumpVelocities[2] = { FX32(1.125), FX32(-1.125) };
const fx32 Blockhopper::walkVelocities[2] = { FX32(1), FX32(-1) };
const fx32 Blockhopper::pushDistances[2] = { FX32(9), FX32(11) };
const CollisionMgr::PointSensor Blockhopper::bottomSensor(0, 0, 0);
const s32 Blockhopper::drops[DROP_COUNT] = { 0, 0, 1, 3, 0 };
const fx32 Blockhopper::platformHeights[BLOCKS_MAX + 1] = { FX32(6), FX32(20), FX32(36), FX32(52), FX32(68) };
const fx32 Blockhopper::sleepingPlatformHeights[BLOCKS_MAX + 1] = { FX32(3), FX32(20), FX32(36), FX32(52), FX32(68) };
const AcConfig Blockhopper::acConfig = {
    { 0, 0, 0, 0 }, GROUP_ENTITY, ATTACK_NONE, 0x93, 0xFFFE, 0, StageEntity::damagePlayerCallback
};
const RotatingPlatformInfo Blockhopper::platformInfo = { 0, 0, FX32(24), FX32(12), FX32(-12), 0, 0 };

const Blockhopper::StateFunction Blockhopper::sJump = &Blockhopper::jumpState;
const Blockhopper::StateFunction Blockhopper::sWakeUp = &Blockhopper::wakeUpState;
const Blockhopper::StateFunction Blockhopper::sShiver = &Blockhopper::shiverState;
const Blockhopper::StateFunction Blockhopper::sSleep = &Blockhopper::sleepState;
const Blockhopper::StateFunction Blockhopper::sHit = &Blockhopper::hitState;
const Blockhopper::StateFunction Blockhopper::sHide = &Blockhopper::hideState;
const Blockhopper::StateFunction Blockhopper::sTurnToFront = &Blockhopper::turnToFrontState;
const Blockhopper::StateFunction Blockhopper::sTurn = &Blockhopper::turnState;
const Blockhopper::StateFunction Blockhopper::sWalk = &Blockhopper::walkState;
const Blockhopper::StateFunction Blockhopper::sLook = &Blockhopper::lookState;
const Blockhopper::StateFunction Blockhopper::sLand = &Blockhopper::landState;

const ActorProfile Blockhopper::profile = { Blockhopper::construct, 0x103, 0x90, Blockhopper::loadResources };

inline void Blockhopper::setHitbox(fx32 height)
{
    hitbox.x = 0;
    hitbox.y = FX_Mul(scale.y, height);
    hitbox.halfWidth = FX_Mul(scale.x, FX32(8));
    hitbox.halfHeight = FX_Mul(scale.y, height);
    activeCollider.config.rect.x = hitbox.x;
    activeCollider.config.rect.y = hitbox.y;
    activeCollider.config.rect.halfWidth = hitbox.halfWidth;
    activeCollider.config.rect.halfHeight = hitbox.halfHeight;
}

// What others stand on: the blocks, or its body without them.
inline void Blockhopper::unlinkSolid()
{
    if (blockCount == 0)
        platform.unlink();
    else
        collider.unlink();
}

inline void Blockhopper::linkPlatform()
{
    platform.init(this, platformInfo, &scale);
    platform.carryMode = Platform::CARRY_BY_STEP;
    platform.link();
}

inline void Blockhopper::setCatchDeep(bool deep)
{
    if (deep)
        platform.flags |= Platform::CATCH_DEEP;
    else
        platform.flags &= ~Platform::CATCH_DEEP;
}

void Blockhopper::postRender3D()
{
    model.getNodePosition(NODE_NECK, neckPosition);
    if (blockCount == 0)
        return;
    Vec3 place(neckPosition);
    place.y += blockOffset + renderOffset.y;
    for (s32 i = 0; i < blockCount; i++) {
        MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
        MTX::rotateY(Game::modelMatrix, rotation.y);
        MTX::rotateX(Game::modelMatrix, rotation.x);
        MTX::rotateZ(Game::modelMatrix, rotation.z);
        blockModel.matrix = Game::modelMatrix;
        blockModel.draw(&scale);
        place.y += BLOCK_SIZE;
    }
}

s32 Blockhopper::onDestroy()
{
    unlinkSolid();
    return 1;
}

bool Blockhopper::updateMain()
{
    if (hitCooldown != 0)
        hitCooldown--;
    if (stoodOn != 0)
        stoodOn--;
    if (!isInState(sJump) && !isInState(sShiver) && !isInState(sWakeUp) && !isInState(sLand) && !isInState(sHit)) {
        if (isMusicBeat(true))
            wakeUpWhenStoodOn();
    }
    if (blockCount == 0)
        updateStomps();
    else
        updateHits();
    updateState();
    if (blockCount == 0)
        platform.follow();
    else
        collider.updatePosition();
    destroyInactive(0);
    blockHit = 0;
    sideHit = 0;
    touched = false;
    return true;
}

s32 Blockhopper::onCreate()
{
    if (!prepareResourcesSafe(0xC0, Memory::gameHeapPtr))
        return 0;
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_EMISSION);
    NNSi_G3dModifyMatFlag(blockModel.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(blockModel.data, true, NNS_G3D_MATFLAG_EMISSION);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);

    drop = settings >> SETTING_ITEM_SHIFT & 0xF;
    u8 look = settings >> SETTING_LOOK_SHIFT & 0xF;
    if (look >= 2)
        look = 1;
    bodyPattern.setFrame(look);
    blockPattern.setFrame(1);
    blockCount = settings & SETTING_BLOCKS;
    if (blockCount == 0)
        blockCount = 1;

    blockOffset = FX32(4);
    colliderInfo.left = -BLOCK_SIZE / 2;
    colliderInfo.top = getHeight(blockCount) + FX32(16);
    colliderInfo.right = BLOCK_SIZE / 2;
    colliderInfo.bottom = FX32(16);
    colliderInfo.topCallback = topCallback;
    colliderInfo.bottomCallback = NULL;
    colliderInfo.sideCallback = sideCallback;
    collider.init(this, colliderInfo, 0, 0, &scale);
    collider.link();

    sideSensor.flags = CollisionMgr::SENSOR_LINE;
    sideSensor.top = FX32(8);
    sideSensor.bottom = getHeight(blockCount) + FX32(12);
    sideSensor.x = FX32(12);
    collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    setHitbox(FX32(8));

    rotationTranslation.x = 0;
    rotationTranslation.y = 0;
    renderOffset.x = 0;
    renderOffset.y = FX32(-1);
    centerOffset.x = 0;
    centerOffset.y = FX32(16);
    centerOffset.z = 0;
    accelV = FX32(-0.25);
    activeSize.x = 128;
    activeSize.y = 128;
    viewOffset.x = 0;
    viewOffset.y = 64;
    renderSize.x = 0;
    renderSize.y = 0;
    alpha = 255;
    fogFlag = false;
    unk49C = 255;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    turning = false;
    lookTimer = 0;
    waitTimer = 0;
    sleepTimer = 0;
    hitCooldown = 0;
    blockHit = 0;
    stoodOn = 0;
    unk6E4 = 1;
    hopped = false;
    sideHit = 0;
    touched = false;
    rotation.y = 0;
    switchState(sSleep);
    return 1;
}

bool Blockhopper::onPrepareResources()
{
    void* bodyFile = FS::Cache::getFile(FILE_BODY);
    if (!model.create(bodyFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    if (!blockModel.create(FS::Cache::getFile(FILE_BLOCK), 0, 0))
        return false;
    if (!bodyPattern.createCtrl(&model.renderObj, FS::Cache::getFile(FILE_BODY_PATTERN), 0, model.texture))
        return false;
    return blockPattern.createCtrl(&blockModel.renderObj, FS::Cache::getFile(FILE_BLOCK_PATTERN), 0, blockModel.texture);
}

bool Blockhopper::updateDefeated()
{
    updateVerticalVelocity();
    applyVelocity();
    updateAnimation();
    destroyInactive((properties & KEEP_INACTIVE) != 0 ? INACTIVE_KEEP : 0);
    return true;
}

bool Blockhopper::hitState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = 0;
        playAnimation(ANIMATION_JUMP_START, FrameCtrl::ONCE);
        waitTimer = HIT_TIME;
        unk6FC = 0;
    } else if (updateStep == -1) {
        scale.y = FX32(1);
    } else {
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision())
            velocity.y = 0;
        if (waitTimer != 0)
            waitTimer--;
        if (waitTimer == 0) {
            if (rotation.y == directionalRotationY[RIGHT] || rotation.y == directionalRotationY[LEFT]) {
                if (getClosestPlayer(NULL, NULL)->direction == direction)
                    switchState(sWalk);
                else
                    switchState(sTurn);
            } else {
                u8 lookedTo = direction;
                switchState(sTurn);
                direction = lookedTo;
            }
        }
        updateColliders();
        model.update();
    }
    return true;
}

bool Blockhopper::hideState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        model.init(ANIMATION_JUMP_START, FrameCtrl::ONCE, FX32(-0.5), model.frameController.getFrameCount());
        setHitbox(FX32(8));
        SND::playSFX(SFX_HIDE, &position);
        animationDelay = HIDE_DELAY;
    } else if (updateStep != -1) {
        if (animationDelay != 0)
            animationDelay--;
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision()) {
            velocity.y = 0;
            landFromHop();
        }
        if (model.finished() && isOnGround() && isInState(sHide)) {
            switchState(sSleep);
            sleepTimer = SLEEP_TIME;
        }
        updateColliders();
        if (animationDelay == 0)
            model.update();
    }
    return true;
}

bool Blockhopper::turnToFrontState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision()) {
            velocity.y = 0;
            landFromHop();
        }
        if (Math::stepFx<s16>(rotation.y, 0, 0x400) && isOnGround())
            switchState(sHide);
        updateColliders();
        model.update();
    }
    return true;
}

bool Blockhopper::turnState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        direction ^= 1;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision()) {
            velocity.y = 0;
            landFromHop();
        }
        if (isOnGround() && rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity)) {
            switchState(sWalk);
            lookTimer = (getRandom() >> 16 & 0x1F) + WALK_TIME;
        }
        updateColliders();
        model.update();
    }
    return true;
}

bool Blockhopper::walkState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_WALK, FrameCtrl::LOOPING, FX32(1), 0);
        velocity.x = walkVelocities[direction];
        velocity.y = 0;
        stepFrame = 0;
        lookTimer = (getRandom() >> 16 & 0x1F) + WALK_TIME;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        bool blocked = false;
        if (!collisionMgr.updateGroundCollision()) {
            blocked = true;                 // it doesn't step off an edge
            position.x = lastPosition.x;
        } else {
            velocity.y = 0;
            landFromHop();
        }
        bool onGround = isOnGround();
        if (collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0))
            blocked = true;
        if (onGround) {
            if (lookTimer != 0)
                lookTimer--;
            if (!isStoodOn())
                switchState(sTurnToFront);
            if (blocked) {
                if (isInState(sWalk))
                    switchState(sTurnToFront);
            } else if (lookTimer == 0 && isInState(sWalk)) {
                switchState(sLook);
                waitTimer = LOOK_TIME;
            }
            fx32 frame = model.frameController.currentFrame + FX32(1) & -FX32(1);
            if ((frame == FX32(1) || frame == FX32(13)) && stepFrame != frame) {
                SND::playSFX(SFX_BLOCK_STEP, &position);
                stepFrame = frame;
            }
        }
        updateColliders();
        model.update();
    }
    return true;
}

bool Blockhopper::lookState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_WAIT, FrameCtrl::LOOPING);
        velocity.x = 0;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision()) {
            velocity.y = 0;
            landFromHop();
        }
        if (isOnGround()) {
            if (waitTimer != 0)
                waitTimer--;
            if (waitTimer == 0) {
                u8 playerDirection = getClosestPlayer(NULL, NULL)->direction;
                if (playerDirection == direction && rotation.y != 0) {
                    switchState(sWalk);
                } else {
                    switchState(sTurn);
                    direction = playerDirection;
                }
            }
        }
        updateColliders();
        model.update();
    }
    return true;
}

bool Blockhopper::landState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_JUMP_END, FrameCtrl::ONCE);
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision())
            velocity.y = 0;
        if (isOnGround() && model.finished()) {
            if (stoodOn != 0) {
                switchState(sLook);
                waitTimer = LOOK_TIME_LANDED;
            } else {
                switchState(sHide);
            }
        }
        updateTurning();
        updateColliders();
        model.update();
    }
    return true;
}

bool Blockhopper::jumpState()
{
    if (updateStep == 0) {
        updateStep++;
        direction = getHorizontalDirectionToPlayer(position);
        turning = true;
        velocity.x = jumpVelocities[direction];
        velocity.y = HOP_SPEED;
        Particle::Handler::createParticle(PARTICLE_DUST, position);
        SND::playSFX(SFX_BLOCK_JUMP, &position);
        if (blockCount == 0)
            setCatchDeep(true);
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision()) {
            velocity.x = 0;
            velocity.y = 0;
            switchState(sLand);
            Particle::Handler::createParticle(PARTICLE_DUST, position);
            if (blockCount == 0)
                setCatchDeep(false);
        }
        if (collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0))
            velocity.x = 0;
        updateTurning();
        updateColliders();
        model.update();
    }
    return true;
}

bool Blockhopper::wakeUpState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_JUMP_START, FrameCtrl::ONCE);
        jumpsAtOnce = false;
        if (stoodOn == 0) {
            model.frameController.setFrame(model.frameController.getFrameCount());
            jumpsAtOnce = true;
        }
        updateColliders();
    } else if (updateStep == -1) {
        jumpsAtOnce = false;
    } else {
        updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        u8 hadHopped = false;
        if (collisionMgr.updateGroundCollision()) {
            velocity.y = 0;
            hadHopped = hopped;
            landFromHop();
        }
        if (collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0))
            velocity.x = 0;
        if (isOnGround()) {
            isMusicBeat(true);
            if (model.finished()) {
                setHitbox(FX32(12));
                if (jumpsAtOnce) {
                    switchState(sJump);
                } else if (stoodOn == 0 && !hadHopped && hopped) {
                    switchState(sJump);
                } else {
                    switchState(sLook);
                    waitTimer = LOOK_TIME_UP;
                }
            } else {
                SND::playSFXContinuous(SFX_SHIVER, &position);
            }
        }
        updateColliders();
        model.update();
    }
    return true;
}

bool Blockhopper::shiverState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_JUMP_READY, FrameCtrl::LOOPING);
    } else if (updateStep != -1) {
        updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision()) {
            velocity.y = 0;
            landFromHop();
        }
        if (isOnGround() && stoodOn == 0 && isMusicBeat(false))
            switchState(sWakeUp);
        if (collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0))
            velocity.x = 0;
        if (!isPlayerNear(NEAR_X, NEAR_Y) && isInState(sShiver))
            switchState(sSleep);
        if (stoodOn != 0 && isInState(sShiver))
            switchState(sWakeUp);
        updatePush();
        SND::playSFXContinuous(SFX_SHIVER, &position);
        model.update();
    }
    return true;
}

bool Blockhopper::sleepState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_BLOCK, FrameCtrl::LOOPING);
        velocity.x = 0;
    } else if (updateStep != -1) {
        if (sleepTimer != 0)
            sleepTimer--;
        updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision()) {
            velocity.y = 0;
            landFromHop();
        }
        if (isOnGround() && sleepTimer == 0 && isPlayerNear(NEAR_X, NEAR_Y))
            switchState(sShiver);
        if (collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0))
            velocity.x = 0;
        updatePush();
        updateSleepingColliders();
        model.update();
    }
    return true;
}

void Blockhopper::updatePush()
{
    if (blockCount == 0 || !touched)
        return;
    const Player& player = *Game::getLocalPlayer();
    fx32 playerX = player.position.x + player.activeCollider.config.rect.x;
    if (player.isMega())
        return;
    s32 size = !player.isMini();
    if (position.y - FX32(4) >= player.position.y)
        return;
    if (MATH_ABS(playerX - position.x) > pushDistances[size])
        return;
    if (playerX > position.x)
        velocity.x = -PUSH_SPEED;
    else
        velocity.x = PUSH_SPEED;
    accelH = FX32(0.125);
    targetVelocity.x = 0;
}

void Blockhopper::wakeUpWhenStoodOn()
{
    if (stoodOn == 0)
        return;
    switchState(sWakeUp);
    model.frameController.currentFrame = 0;
}

void Blockhopper::landFromHop()
{
    if (!hopped)
        return;
    Particle::Handler::createParticle(PARTICLE_DUST, position);
    hopped = false;
    if (blockCount == 0)
        setCatchDeep(false);
}

bool Blockhopper::isMusicBeat(bool hops)
{
    if (!isOnGround() || SND::bgmVariables[2] <= 0)
        return false;
    if (hops) {
        velocity.y = isInState(sSleep) && stoodOn == 0 ? SLEEPING_HOP_SPEED : HOP_SPEED;
        if (blockCount == 0)
            setCatchDeep(true);
        Particle::Handler::createParticle(PARTICLE_DUST, position);
        hopped = true;
    }
    return true;
}

bool Blockhopper::isStoodOn() const
{
    return stoodOn != 0;
}

bool Blockhopper::isPlayerNear(fx32 x, fx32 y) const
{
    const Vec3& place = Game::getLocalPlayer()->position;
    fx32 dx = place.x - position.x;
    fx32 dy = place.y - position.y;
    return MATH_ABS(dx) < x && MATH_ABS(dy) < y;
}

bool Blockhopper::updateTurning()
{
    if (turning && rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity)) {
        turning = false;
        return true;
    }
    return false;
}

void Blockhopper::updateColliders()
{
    if (blockCount != 0) {
        fx32 bottom = getBottom();
        colliderInfo.top = bottom + getHeight(blockCount);
        colliderInfo.bottom = bottom;
        collider.init(this, colliderInfo, 0, 0, &scale);
        sideSensor.bottom = getHeight(blockCount) + FX32(12);
    } else {
        platform.setHeight(neckPosition.y - position.y + platformHeights[blockCount], scale.y);
        sideSensor.bottom = FX32(16);
    }
}

void Blockhopper::updateSleepingColliders()
{
    if (blockCount != 0) {
        colliderInfo.left = -BLOCK_SIZE / 2;
        colliderInfo.top = getHeight(blockCount) + FX32(16);
        colliderInfo.right = BLOCK_SIZE / 2;
        colliderInfo.bottom = FX32(16);
        collider.init(this, colliderInfo, 0, 0, &scale);
        sideSensor.bottom = getHeight(blockCount) + FX32(12);
    } else {
        platform.setHeight(neckPosition.y - position.y + sleepingPlatformHeights[blockCount], scale.y);
        sideSensor.bottom = FX32(16);
    }
}

inline void Blockhopper::burst()
{
    Vec3 place(position);
    place.y += FX32(16);
    Particle::Handler::createBigSmokePuff(place);
    leaveItem();
    platform.unlink();
    activeCollider.unlink();
    destroy(true);
}

void Blockhopper::updateStomps()
{
    u8 stomps = 0;
    for (PlatformMgr* manager = platform.managers; manager != NULL; manager = manager->next) {
        if (manager->owner->actorType != ACTOR_PLAYER)
            continue;
        const Player& player = *(const Player*)manager->owner;
        stoodOn = STAND_TIME;
        if (player.isMini())
            continue;
        if (player.actionFlag & Player::ACTION_GROUND_POUNDING) {
            if (hitCooldown == 0) {
                stomps++;
                linkedPlayerID = player.linkedPlayerID;
            }
        } else if (player.isMega()) {
            stomps++;
            linkedPlayerID = player.linkedPlayerID;
        }
    }
    if (stomps == 0 || blockCount != 0)
        return;
    getScorePointsRegular(1, 0, FX32(24), linkedPlayerID);
    burst();
}

void Blockhopper::updateHits()
{
    if (sideHit != 0)
        breakBlocks();
    if (hitCooldown != 0)
        return;
    if (stoodOn != 0 && (Game::getPlayer(Game::localPlayerID)->collisionMgr.collisionResult & CollisionMgr::CEILING_ANY)
            && velocity.y > 0)
        velocity.y = THROW_OFF_SPEED;
    if (blockHit == 0 || blockCount == 0)
        return;
    blockCount--;
    hitCooldown = blockHit;
    Block::spawnPieces(position.x - BLOCK_SIZE / 2, position.y + (getBottom() + getHeight(blockCount) - BLOCK_SIZE / 2),
                       Block::UPWARDS, 1, 0, linkedPlayerID, 0);
    if (!isInState(sShiver) && !isInState(sWakeUp) && !isInState(sJump))
        switchState(sHit);
    if (blockCount == 0) {
        collider.unlink();
        linkPlatform();
    }
    if (isInState(sSleep))
        updateSleepingColliders();
    else
        updateColliders();
}

void Blockhopper::sideCallback(StageActor& self, StageActor& other)
{
    if (other.actorType != ACTOR_PLAYER)
        return;
    Blockhopper& hopper = static_cast<Blockhopper&>(self);
    const Player& player = static_cast<const Player&>(other);
    if (player.isMega())
        hopper.sideHit = HIT_BY_MEGA;
    else if (player.currentPowerup == POWERUP_SHELL && player.getShellState() != SHELL_NONE)
        hopper.sideHit = HIT_BY_SHELL;
}

void Blockhopper::topCallback(StageActor& self, StageActor& other)
{
    if (other.actorType != ACTOR_PLAYER)
        return;
    Blockhopper& hopper = static_cast<Blockhopper&>(self);
    const Player& player = static_cast<const Player&>(other);
    hopper.stoodOn = STAND_TIME;
    if (player.isMini())
        return;
    if (player.actionFlag & Player::ACTION_GROUND_POUNDING) {
        hopper.blockHit = player.currentPowerup == POWERUP_SMALL ? SMALL_POUND_COOLDOWN : STOMP_COOLDOWN;
        hopper.linkedPlayerID = player.linkedPlayerID;
        if (hopper.isInState(sJump))
            hopper.velocity.y = THROW_OFF_SPEED;
    } else if (player.isMega()) {
        hopper.blockHit = STOMP_COOLDOWN;
        hopper.linkedPlayerID = player.linkedPlayerID;
    }
}

void Blockhopper::leaveItem()
{
    if (drop == DROP_NOTHING)
        return;
    Vec3 place(position.x, position.y + FX32(16), 0);
    dropItem(place, drops[drop], linkedPlayerID, Item::SPAWN_THROWN << Item::SETTING_BEHAVIOR_SHIFT, true, false);
}

void Blockhopper::breakBlocks()
{
    if (blockCount == 0)
        return;
    fx32 y = neckPosition.y - BLOCK_SIZE / 2 + blockOffset;
    for (u16 i = blockCount; i != 0; i--)
        Block::spawnPieces(position.x - BLOCK_SIZE / 2, y + getHeight(i), Block::UPWARDS, 1, 0, linkedPlayerID, 0);
    blockCount = 0;
    collider.unlink();
    linkPlatform();
    collider.unlink();
}

void Blockhopper::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    platform.unlink();
    collider.unlink();
    StageEntity::defeat(velocityX, velocityY, accelY, arg);
}

void Blockhopper::onBlueShellHit()
{
    unlinkSolid();
    StageEntity::onBlueShellHit();
}

void Blockhopper::onFireballHit()
{
}

void Blockhopper::onGroundPound()
{
}

void Blockhopper::onMegaHit()
{
    breakBlocks();
    unlinkSolid();
    Game::addMegaDestructionScore(linkedPlayerID, MEGA_SCORE);
    StageEntity::onBlueShellHit();
}

void Blockhopper::onStomped()
{
    burst();
}

void Blockhopper::entityCollision(ActiveCollider& self, StageActor& actor)
{
    fx32 overlap = activeCollider.intersectionDistX[GROUP_ENTITY];
    if ((direction == LEFT && overlap > 0) || (direction == RIGHT && overlap < 0)) {
        if (isInState(sWalk))
            switchState(sTurnToFront);
    }
}

void Blockhopper::damagePlayer(ActiveCollider& self, Player& player)
{
    Blockhopper& hopper = *static_cast<Blockhopper*>(self.owner);
    fx32 overlapX = self.intersectionDistX[GROUP_PLAYER];
    fx32 overlapY = self.intersectionDistY[GROUP_PLAYER];
    if (hopper.blockCount == 0 && overlapY < 0 && MATH_ABS(overlapY * 2) < FX32(8)) {
        if (player.actionFlag & Player::ACTION_GROUND_POUNDING)
            setStompCollision(player);
        return;
    }
    u8 pushes = 0;
    if (MATH_ABS(overlapY * 2) < FX32(8)) {
        if (hopper.velocity.y < 0) {
            if (player.getShellState() != SHELL_IDLE)
                player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
        } else {
            pushes++;
        }
    } else {
        pushes++;
    }
    hopper.touched = true;
    if (pushes == 0)
        return;
    player.velH = 0;
    player.limitedHorizontalWarp(-overlapX * 2);
}

bool Blockhopper::updateState()
{
    if (updateFunction == NULL)
        switchState(sSleep);
    return (this->**updateFunction)();
}

bool Blockhopper::switchState(const StateFunction& function)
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

bool Blockhopper::loadResources()
{
    FS::Cache::loadFile(FILE_BODY, false);
    FS::Cache::loadFile(FILE_BLOCK, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_BODY_PATTERN, false);
    FS::Cache::loadFile(FILE_BLOCK_PATTERN, false);
    return true;
}

Object* Blockhopper::construct()
{
    return new Blockhopper;
}

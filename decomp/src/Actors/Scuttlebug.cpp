// ov080
#include "Actors/Scuttlebug.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_ANIMATION = 0x509, FILE_MODEL = 0x50A };
enum { SFX_SCUTTLEBUG_JUMP = 0x9F, SFX_SCUTTLEBUG_APPEAR = 0xA0, SFX_SCUTTLEBUG_FOOT = 0xA1 };

#define PROPERTY_NOT_COUNTED 0x2000         // as in EventController.cpp

#define GRAVITY FX32(-0.1875)
#define JUMP_GRAVITY FX32(-0.3125)
#define JUMP_VELOCITY FX32(4)
#define STOMP_JUMP_VELOCITY FX32(0.28125)
#define SIGHT FX32(80)                      // it runs after a player that near
#define HIDE_RANGE 96                       // in pixels

#define SHORTEST_LENGTH FX32(64)            // of the thread, when it isn't down
#define THREAD_LIFT FX32(64)                // how far it goes up from the lowest place
#define THREAD_SPEED_STEP FX32(0.09375)
#define THREAD_UP_SPEED FX32(1.5)

#define HANG_ANGLE_X 0x3C00
#define HANG_HEAD_ANGLE (-0x3000)
#define TURN_SPEED 0x400
#define SPIN_SPEED 0x100
#define HIT_SPIN_SPEED 0x1000

enum {
    SQUASH_TIME = 30,
    WALL_TIME = 109,
    TURN_TIME = 16,
    PAUSE_TIME = 16,
    LET_GO_TIME = 8,
    DROP_TIME = 48,
    HIT_SPIN_TIME = 64
};

const s32 Scuttlebug::ranges[2] = { 256, 256 };
const fx32 Scuttlebug::threadSpeeds[2] = { FX32(2), FX32(1) };
const fx32 Scuttlebug::chaseSpeeds[2] = { FX32(1), FX32(-1) };
const fx32 Scuttlebug::walkSpeeds[2] = { FX32(0.5), FX32(-0.5) };
const fx32 Scuttlebug::withdrawSpeeds[2] = { FX32(4), FX32(8) };
const fx32 Scuttlebug::threadAccelerations[2] = { FX32(0.125), FX32(0.0625) };
const CollisionMgr::PointSensor Scuttlebug::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor Scuttlebug::sideSensor(CollisionMgr::SENSOR_POINT, FX32(16), FX32(7));
const AcConfig Scuttlebug::acConfig = {
    { 0, FX32(1), FX32(6), FX32(7) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};
const ActorProfile Scuttlebug::profile = { construct, 0x75, 0x87, loadResources };

const Scuttlebug::StateFunction Scuttlebug::hideFunction = &Scuttlebug::hideState;
const Scuttlebug::StateFunction Scuttlebug::squashedFunction = &Scuttlebug::squashedState;
const Scuttlebug::StateFunction Scuttlebug::turnFunction = &Scuttlebug::turnState;
const Scuttlebug::StateFunction Scuttlebug::slowDownFunction = &Scuttlebug::slowDownState;
const Scuttlebug::StateFunction Scuttlebug::chaseFunction = &Scuttlebug::chaseState;
const Scuttlebug::StateFunction Scuttlebug::jumpFunction = &Scuttlebug::jumpState;
const Scuttlebug::StateFunction Scuttlebug::turnToPlayerFunction = &Scuttlebug::turnToPlayerState;
const Scuttlebug::StateFunction Scuttlebug::walkFunction = &Scuttlebug::walkState;
const Scuttlebug::StateFunction Scuttlebug::letGoFunction = &Scuttlebug::letGoState;
const Scuttlebug::StateFunction Scuttlebug::climbFunction = &Scuttlebug::climbState;
const Scuttlebug::StateFunction Scuttlebug::hangFunction = &Scuttlebug::hangState;
const Scuttlebug::StateFunction Scuttlebug::dropFunction = &Scuttlebug::dropState;
const Scuttlebug::StateFunction Scuttlebug::noticeFunction = &Scuttlebug::noticeState;
const Scuttlebug::StateFunction Scuttlebug::waitFunction = &Scuttlebug::waitState;

inline void Scuttlebug::updateHitbox()
{
    activeCollider.config.rect = hitbox;
}

inline void Scuttlebug::initHitbox(fx32 y, fx32 halfWidth, fx32 halfHeight)
{
    hitbox.x = 0;
    hitbox.y = FX_Mul(scale.y, y);
    hitbox.halfWidth = FX_Mul(scale.x, halfWidth);
    hitbox.halfHeight = FX_Mul(scale.y, halfHeight);
    updateHitbox();
    centerOffset.x = 0;
    centerOffset.y = FX_Mul(scale.y, y);
    centerOffset.z = 0;
}

inline bool Scuttlebug::updateGround()
{
    if (collisionMgr.updateGroundCollision() == CollisionMgr::NOTHING)
        return false;
    velocity.y = 0;
    return true;
}

inline void Scuttlebug::updateSpeed(fx32 step, fx32 max)
{
    speed += step;
    if (speed >= max)
        speed = max;
}

void Scuttlebug::preRender3D()
{
    if (!thread.curledUp)
        thread.render();
}

bool Scuttlebug::updateMain()
{
    if (!hides)
        thread.update();
    if (threadState != THREAD_GONE) {
        if (threadState == THREAD_WITHDRAWS)
            withdrawThread();
        Vec3 end = thread.getEnd();
        if (threadState == THREAD_HOLDS) {
            position.x = end.x;
            position.y = end.y;
        }
    }
    countDown(wallCooldown);
    countDown(turnCooldown);
    countDown(spinTimer);
    updateState();
    thread.targetLength = threadLength;
    updateColliderLink();
    destroyInactive(0);
    return true;
}

s32 Scuttlebug::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    u32 bits = settings;
    walks = bits & SETTING_WALKS;
    if (walks == 0)
        range = 1;
    else
        range = bits >> SETTING_RANGE_SHIFT;
    endLength = ((bits >> SETTING_LENGTH_SHIFT) + 5 & 0xF) << 16;
    properties = PROPERTY_1 | PROPERTY_NOT_COUNTED | NO_FIREBALL;
    spawnSettings = 0;
    threadState = THREAD_HOLDS;
    turnCooldown = 0;
    touchedWall = 0;
    withdrawSpeed = 0;
    wasSeen = false;
    spinTimer = 0;
    spinSpeed = SPIN_SPEED;
    wallCooldown = 0;
    unk5FC = 0;
    hides = 0;
    walking = 0;
    if (walks != 0 && range == 0)
        hides = 1;

    setModelCallback(modelCallback);
    setModelOwner(this);
    scale.x = FX32(2);
    scale.y = FX32(2);
    scale.z = FX32(2);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    initHitbox(FX32(1), FX32(6), FX32(7));
    colliderLinked = 0;
    rotationTranslation.x = 0;
    rotationTranslation.y = FX32(16);
    renderOffset.x = 0;
    renderOffset.y = FX32(-8);
    alpha = 0xFF;
    fogFlag = false;
    unk49C = 0xFF;
    if (range != 0) {
        activeSize.x = 32;
        activeSize.y = 128;
        viewOffset.x = 0;
        viewOffset.y = 0;
    } else {
        activeSize.x = 32;
        activeSize.y = 256;
        viewOffset.x = 0;
        viewOffset.y = 128;
    }
    renderSize.x = 0;
    renderSize.y = 0;

    Vec3 top(position.x, position.y + FX32(8), position.z - FX32(32));
    threadLength = SHORTEST_LENGTH;
    startLength = threadLength;
    threadTop.x = top.x;
    threadTop.y = top.y;
    threadTop.z = top.z;
    thread.init(top);
    thread.updateFunction = &ScuttlebugThread::fall;
    thread.targetLength = SHORTEST_LENGTH;
    thread.update();
    Vec3 end = thread.getEnd();
    position.x = end.x;
    position.y = end.y;
    rotation.x = HANG_ANGLE_X;
    headAngle = HANG_HEAD_ANGLE;
    playAnimation(ANIMATION_HANG);
    if (hides)
        switchState(&hideFunction);
    else
        switchState(&waitFunction);
    return 1;
}

void Scuttlebug::setModelCallback(NNSG3dSbcCallBackFunc function)
{
    model.setCommandCallback(function, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
}

void Scuttlebug::modelCallback(NNSG3dRS* rs)
{
    if (rs->c[1] != NODE_HEAD)
        return;
    const Scuttlebug* self = (const Scuttlebug*)rs->pRenderObj->ptrUser;
    if (self == NULL)
        return;
    rs->pJntAnmResult->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
    MTX::setRotationX(Game::modelMatrix, self->headAngle);
    MTX::getRotation(Game::modelMatrix, rs->pJntAnmResult->rot);
}

void Scuttlebug::setModelOwner(void* owner)
{
    model.setOwner(owner);
}

bool Scuttlebug::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

inline void Scuttlebug::updateThread()
{
    if (threadState != THREAD_GONE && threadState == THREAD_WITHDRAWS)
        withdrawThread();
    thread.update();
}

inline void Scuttlebug::destroyWithThread()
{
    if (threadState == THREAD_GONE) {
        thread.targetLength = threadLength;
        if (thread.curledUp)
            destroyInactive((properties & KEEP_INACTIVE) != 0 ? INACTIVE_KEEP : 0);
    }
}

bool Scuttlebug::updateDefeatedMega()
{
    updateThread();
    rotation.x += 0xC00;
    applyVelocity();
    updateVerticalVelocity();
    model.update();
    destroyWithThread();
    return true;
}

bool Scuttlebug::updateDefeated()
{
    updateThread();
    rotation.x += 0x300;
    updateVerticalVelocity();
    applyVelocity();
    checkLiquidCollision(position, lastPosition, liquidWaveLevel, true);
    model.update();
    destroyWithThread();
    return true;
}

bool Scuttlebug::squashedState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        scale.y = FX32(0.9);
        squashTimer = SQUASH_TIME;
        letThreadGo();
    } else if (updateStep != -1) {
        updateGround();
        if (squashTimer != 0)
            squashTimer--;
        else
            destroy(true);
    }
    return true;
}

bool Scuttlebug::turnState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        direction ^= 1;
        turnCooldown = 0;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateGround();
        if (rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity)) {
            turnCooldown = touchedWall ? TURN_TIME : 0;
            switchState(&walkFunction);
        }
        hitbox.x = 0;
        updateHitbox();
        updateFootsteps();
        model.update();
    }
    return true;
}

bool Scuttlebug::slowDownState()
{
    if (updateStep == 0) {
        updateStep++;
        accelH = FX32(0.03125);
        touchedWall = 0;
    } else if (updateStep != -1) {
        speed -= FX32(0.0625);
        if (speed <= FX32(1))
            speed = FX32(1);
        targetVelocity.x = 0;
        updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        updateGround();
        if (updateSideSensors() != CollisionMgr::NOTHING) {
            switchState(&turnFunction);
            touchedWall = 1;
            if (wallCooldown == 0)
                wallCooldown = WALL_TIME;
        }
        if (velocity.x == 0 && isInState(slowDownFunction))
            switchState(&turnFunction);
        updateFootsteps();
        model.frameController.speed = speed;
        model.update();
    }
    return true;
}

bool Scuttlebug::chaseState()
{
    if (updateStep == 0) {
        updateStep++;
        accelH = FX32(0.09375);
        speed = 0;
        touchedWall = 0;
        model.frameController.speed = speed;
    } else if (updateStep != -1) {
        if (turnUpright()) {
            updateSpeed(FX32(0.125), FX32(2));
            targetVelocity.x = chaseSpeeds[direction];
            updateHorizontalVelocity();
            updateVerticalVelocity();
            applyMovement();
        }
        updateGround();
        if (updateSideSensors() != CollisionMgr::NOTHING) {
            switchState(&turnFunction);
            touchedWall = 1;
            speed = FX32(1);
            if (wallCooldown == 0)
                wallCooldown = WALL_TIME;
        }
        if (!checkPlayersInRange(SIGHT, SIGHT) && isInState(chaseFunction))
            switchState(&slowDownFunction);
        if (turnCooldown == 0 && wallCooldown == 0 && direction != getHorizontalDirectionToPlayer(position)
            && isInState(chaseFunction))
            switchState(&slowDownFunction);
        updateFootsteps();
        model.frameController.speed = speed;
        model.update();
    }
    return true;
}

bool Scuttlebug::jumpState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = JUMP_VELOCITY;
        accelV = JUMP_GRAVITY;
        SND::playSFX(SFX_SCUTTLEBUG_JUMP, &position);
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (updateGround())
            switchState(&chaseFunction);
        model.update();
    }
    return true;
}

bool Scuttlebug::turnToPlayerState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        direction ^= 1;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        bool onGround = updateGround();
        if (rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity) && onGround)
            switchState(&jumpFunction);
        hitbox.x = 0;
        updateHitbox();
        updateFootsteps();
        model.update();
    }
    return true;
}

bool Scuttlebug::walkState()
{
    if (updateStep == 0) {
        updateStep++;
        touchedWall = 0;
        speed = 0;
        accelH = FX32(0.125);
        footstepFrame = FX32(14);
    } else if (updateStep != -1) {
        if (turnUpright()) {
            updateSpeed(FX32(0.0625), FX32(1));
            targetVelocity.x = walkSpeeds[direction];
            updateHorizontalVelocity();
            updateVerticalVelocity();
            applyMovement();
        }
        bool onGround = updateGround();
        if (updateSideSensors() != CollisionMgr::NOTHING) {
            switchState(&turnFunction);
            touchedWall = 1;
            speed = FX32(1);
        }
        if (turnCooldown == 0 && wallCooldown == 0 && checkPlayersInRange(SIGHT, SIGHT) && isInState(walkFunction)) {
            if (direction != getHorizontalDirectionToPlayer(position))
                switchState(&turnToPlayerFunction);
            else if (onGround)
                switchState(&jumpFunction);
        }
        updateFootsteps();
        model.frameController.speed = speed;
        model.update();
    }
    return true;
}

// One near the first frames of the animation and one near the last ones.
void Scuttlebug::updateFootsteps()
{
    fx32 frame = model.frameController.currentFrame + FX32(1) & -FX32(1);
    if ((frame == FX32(1) || frame == FX32(2)) && footstepFrame >= FX32(8)) {
        footstepFrame = frame;
        SND::playSFX(SFX_SCUTTLEBUG_FOOT, &position);
    }
    if ((frame == FX32(14) || frame == FX32(15)) && footstepFrame < FX32(8)) {
        footstepFrame = frame;
        SND::playSFX(SFX_SCUTTLEBUG_FOOT, &position);
    }
}

bool Scuttlebug::letGoState()
{
    if (updateStep == 0) {
        updateStep++;
        accelV = GRAVITY;
        letThreadGo();
        forceRender = true;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
        endAngleX = 0;
        turnBits = 0;
        direction = getHorizontalDirectionToPlayer(position);
        endAngleY = directionalRotationY[direction];
        initHitbox(FX32(5), FX32(5), FX32(5));
        pause = LET_GO_TIME;
        unk5FC = 0;
        walking = 1;
        playAnimation(ANIMATION_WALK);
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (pause != 0)
            pause--;
        else
            turnUpright();
        if (updateGround())
            switchState(&walkFunction);
        collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0);
        model.update();
    }
    return true;
}

bool Scuttlebug::climbState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        threadLength -= FX32(1);
        if (threadLength <= SHORTEST_LENGTH) {
            threadLength = SHORTEST_LENGTH;
            switchState(&waitFunction);
        }
        Math::stepFx<s16>(rotation.y, 0, 0x800);
        model.update();
    }
    return true;
}

bool Scuttlebug::hangState()
{
    if (updateStep == 0) {
        updateStep++;
        cameDown = 0;
        movesDown = true;
        threadSpeed = 0;
        spinSpeed = SPIN_SPEED;
    } else if (updateStep != -1) {
        if (!cameDown) {
            if (moveOnThread(false))
                cameDown = 1;
        } else {
            if (pause != 0)
                pause--;
            else
                moveOnThread(true);
            if (!isPlayerNear())
                switchState(&climbFunction);
        }
        if (spinTimer == 0) {
            spinSpeed -= 0x100;
            if (spinSpeed <= SPIN_SPEED)
                spinSpeed = SPIN_SPEED;
        }
        rotation.y += spinSpeed;
        model.update();
    }
    return true;
}

// It gets faster until it is 8 pixels away from the end, then slower.
bool Scuttlebug::moveOnThread(s32 slowly)
{
    if (!movesDown) {
        fx32 top = endLength - THREAD_LIFT;
        threadLength -= threadSpeed;
        if (threadLength <= top + FX32(8)) {
            threadSpeed -= THREAD_SPEED_STEP;
            if (threadSpeed <= THREAD_SPEED_STEP)
                threadSpeed = THREAD_SPEED_STEP;
        } else {
            threadSpeed += THREAD_SPEED_STEP;
            if (threadSpeed >= THREAD_UP_SPEED)
                threadSpeed = THREAD_UP_SPEED;
        }
        if (threadLength > top)
            return false;
        threadLength = top;
        pause = PAUSE_TIME;
        movesDown = true;
        threadSpeed = 0;
        return true;
    }
    threadLength += threadSpeed;
    if (threadLength >= endLength - FX32(8)) {
        threadSpeed -= threadAccelerations[slowly];
        if (threadSpeed <= threadAccelerations[slowly])
            threadSpeed = threadAccelerations[slowly];
    } else {
        threadSpeed += threadAccelerations[slowly];
        if (threadSpeed >= threadSpeeds[slowly])
            threadSpeed = threadSpeeds[slowly];
    }
    if (threadLength < endLength)
        return false;
    threadLength = endLength;
    pause = PAUSE_TIME;
    movesDown = false;
    threadSpeed = 0;
    return true;
}

bool Scuttlebug::dropState()
{
    if (updateStep == 0) {
        updateStep++;
        cooldownA = DROP_TIME;
    } else if (updateStep != -1) {
        if (cooldownA == 0) {
            thread.updateFunction = &ScuttlebugThread::swing;
            threadLength = thread.length;
            if (walks == 0)
                switchState(&hangFunction);
            else
                switchState(&letGoFunction);
        }
        model.update();
    }
    return true;
}

bool Scuttlebug::noticeState()
{
    if (updateStep == 0) {
        updateStep++;
        wasSeen = true;
    } else if (updateStep != -1) {
        if (!isPlayerNear()) {
            if (isInState(noticeFunction))
                switchState(&climbFunction);
        } else {
            switchState(&dropFunction);
        }
        model.update();
    }
    return true;
}

bool Scuttlebug::waitState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (isPlayerNear()) {
            SND::playSFX(SFX_SCUTTLEBUG_APPEAR, &position);
            if (wasSeen)
                switchState(&hangFunction);
            else
                switchState(&noticeFunction);
        }
        model.update();
    }
    return true;
}

bool Scuttlebug::hideState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        s32 distanceX;
        s32 distanceY;
        getClosestPlayer(&distanceX, &distanceY);
        if (MATH_ABS(distanceX) <= HIDE_RANGE) {
            SND::playSFX(SFX_SCUTTLEBUG_APPEAR, &position);
            switchState(&noticeFunction);
            hides = 0;
        }
        model.update();
    }
    return true;
}

bool Scuttlebug::isPlayerNear()
{
    s32 distanceX;
    s32 distanceY;
    getClosestPlayer(&distanceX, &distanceY);
    return MATH_ABS(distanceX) <= ranges[range];
}

void Scuttlebug::withdrawThread()
{
    threadLength -= withdrawSpeeds[withdrawSpeed];
    if (threadLength <= 0) {
        threadLength = 0;
        threadState = THREAD_GONE;
    }
}

bool Scuttlebug::turnUpright()
{
    if (turnBits == TURNED_ALL)
        return true;
    if (!(turnBits & TURNED_X) && Math::stepFx<s16>(rotation.x, endAngleX, TURN_SPEED))
        turnBits |= TURNED_X;
    if (!(turnBits & TURNED_Y) && Math::stepFx<s16>(rotation.y, endAngleY, TURN_SPEED))
        turnBits |= TURNED_Y;
    if (!(turnBits & TURNED_UP)) {
        renderOffset.y += FX32(2);
        if (renderOffset.y >= 0) {
            turnBits |= TURNED_UP;
            renderOffset.y = 0;
        }
    }
    if (!(turnBits & TURNED_HEAD)) {
        headAngle += 0x800;
        if (headAngle >= 0) {
            headAngle = 0;
            setModelCallback(NULL);
            turnBits |= TURNED_HEAD;
        }
    }
    return false;
}

bool Scuttlebug::letThreadGo()
{
    if (threadState != THREAD_HOLDS)
        return false;
    thread.letGo();
    threadState = THREAD_WITHDRAWS;
    withdrawSpeed = 1;
    return true;
}

void Scuttlebug::updateColliderLink()
{
    if (-Stage::cameraY[Game::localPlayerID] < position.y) {
        if (colliderLinked) {
            activeCollider.unlink();
            colliderLinked = 0;
        }
    } else if (!colliderLinked) {
        activeCollider.link();
        colliderLinked = 1;
    }
}

void Scuttlebug::onBlockHit()
{
    StageEntity::onBlockHit();
    letThreadGo();
}

void Scuttlebug::onBlueShellHit()
{
    StageEntity::onBlueShellHit();
    letThreadGo();
}

void Scuttlebug::onMegaHit()
{
    StageEntity::onMegaHit();
    letThreadGo();
}

void Scuttlebug::onStarmanHit()
{
    StageEntity::onStarmanHit();
    letThreadGo();
}

void Scuttlebug::onFireballHit()
{
    StageEntity::onFireballHit();
    letThreadGo();
}

void Scuttlebug::onEntityHit()
{
    StageEntity::onEntityHit();
    letThreadGo();
}

void Scuttlebug::onStomped()
{
    activeCollider.unlink();
    if (walks == 1 && threadState != THREAD_HOLDS && turnBits != 0) {
        switchState(&squashedFunction);
        return;
    }
    targetVelocity.y = FX32(-4);
    defeat(0, FX32(-0.5), GRAVITY, 0);
    letThreadGo();
}

void Scuttlebug::damagePlayer(ActiveCollider& self, Player& player)
{
    if (updateStateID == UPDATE_DEFEATED)
        return;
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, false);
    if (stomp != STOMP_NONE) {
        if (stomp != STOMP_MINI)
            setStompCollision(player);
        return;
    }
    spinTimer = HIT_SPIN_TIME;
    spinSpeed = HIT_SPIN_SPEED;
    if (!walking) {
        if (player.getShellState() != SHELL_IDLE)
            player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
        return;
    }
    u8 side = getDirectionOf(self.intersectionDistX[GROUP_PLAYER]);
    if (player.getShellState() == SHELL_IDLE) {
        if (direction != side && !isInState(turnFunction))
            switchState(&turnFunction);
        return;
    }
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return;
    if (isInState(turnToPlayerFunction)) {
        switchState(&jumpFunction);
        velocity.x = 0;
    } else if (isInState(turnFunction)) {
        switchState(&walkFunction);
        velocity.x = 0;
    }
    direction = isInFrontOfTarget(player);
    endAngleY = directionalRotationY[direction];
    rotation.y = directionalRotationY[direction];
}

bool Scuttlebug::updateState()
{
    if (updateFunction == NULL)
        switchState(&waitFunction);
    return (this->**updateFunction)();
}

bool Scuttlebug::switchState(const StateFunction* function)
{
    if (updateFunction != function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool Scuttlebug::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* Scuttlebug::construct()
{
    return new Scuttlebug;
}

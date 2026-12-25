// ov078
#include "Actors/Shark.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x523,
    FILE_MODEL = 0x524
};

enum {                                      // frames
    WAIT_TIME = 16,
    WAIT_TIME_ROLLING = 24,
    FAST_ANIMATION_TIME = 6,                // before it rushes
    ROLL_DELAY = 60
};

#define SIZE 0x1666
#define SIZE_SMALL 0xB33
#define CENTER_Z FX32(192)

// These two times rotation.y, which is 4 or -4 when read as a fixed-point number.
#define MOUTH_DISTANCE FX32(7.5)
#define CENTER_DISTANCE_SMALL FX32(1)

#define ON_ITS_SIDE 0x4000
#define ROLL_OVER_STEP 0x100
#define ROLL_MIN_ON_SIDE 0x2800
#define ROLL_MAX_ON_SIDE 0x5800

const s16 Shark::turnSteps[2] = { 0x200, -0x200 };
const s16 Shark::rotationsY[2] = { 0x4000, -0x4000 };
const s16 Shark::rollSteps[RUSH_KIND_COUNT] = { 0x80, 0x100, 0x100 };
const s16 Shark::rollLimits[RUSH_KIND_COUNT] = { 0x600, 0x400, 0x400 };
// The game's own has no third number, and neither has rushDecelerations: it reads the next table's first one.
const fx32 Shark::swimInDecelerations[RUSH_KIND_COUNT] = { FX32(0.03125), FX32(0.03125), FX32(3) };
const fx32 Shark::rolledVelocitiesFast[2] = { FX32(3), FX32(-3) };
const fx32 Shark::rushVelocitiesFast[2] = { FX32(3), FX32(-3) };
const fx32 Shark::rushVelocitiesRolling[2] = { FX32(1.5), FX32(-2) };
const fx32 Shark::rushVelocitiesOnSide[2] = { FX32(1.75), FX32(-1.75) };
const fx32 Shark::patrolStartVelocities[2] = { FX32(0.5), FX32(-0.5) };
const fx32 Shark::velocitiesFast[2] = { FX32(2), FX32(-2) };
const fx32 Shark::velocitiesOnSide[2] = { FX32(0.75), FX32(-0.75) };
const fx32 Shark::velocitiesRolling[2] = { FX32(2.5), FX32(-1) };
const fx32 Shark::defeatedVelocities[2] = { FX32(0.5), FX32(-0.5) };
const fx32 Shark::rushDecelerations[RUSH_KIND_COUNT] = { FX32(0.03125), FX32(0.03125), FX32(1) };
const fx32 Shark::patrolVelocities[2] = { FX32(1), FX32(-1) };
const fx32 Shark::patrolAccel = 0x20;
const fx32 Shark::patrolDistance = FX32(32);
const AcConfig Shark::acConfig = {
    { 0, FX32(8), FX32(28), FX32(10) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_FIREBALL),
    AC_BIT(ATTACK_FIREBALL) | AC_BIT(ATTACK_STARMAN), 0, damagePlayerCallback
};
const AcConfig Shark::smallAcConfig = {
    { 0, FX32(4), FX32(18), FX32(5) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_FIREBALL),
    AC_BIT(ATTACK_FIREBALL) | AC_BIT(ATTACK_STARMAN), 0, damagePlayerCallback
};

const Shark::StateFunction Shark::patrolFunction = &Shark::patrolState;
const Shark::StateFunction Shark::rushFunction = &Shark::rushState;
const ActorProfile Shark::profile = { construct, SHARK, 0x56, loadResources };

inline void Shark::updateCenter()
{
    fx32 x = FX_Mul(rotation.y, centerDistance);
    activeCollider.config.rect.x = -x;
    centerOffset.x = x;
    centerOffset.y = centerHeight;
    centerOffset.z = 0;
    if (!isSmall) {
        mouthRect.x = FX_Mul(rotation.y, MOUTH_DISTANCE);
        mouthCollider.config.rect = mouthRect;
    }
}

inline void Shark::roll(s16 min, s16 max)
{
    if (!rollsBack) {
        rotation.z += rollSteps[rushKind];
        if (rotation.z >= max) {
            rotation.z = max;
            rollsBack = true;
        }
    } else {
        rotation.z -= rollSteps[rushKind];
        if (rotation.z <= min) {
            rotation.z = min;
            rollsBack = false;
        }
    }
}

s32 Shark::onDestroy()
{
    unlinkMouth();
    return true;
}

void Shark::onCleanupResources()
{
}

s32 Shark::onRender()
{
    StageEntity3DAnm::onRender();
    return true;
}

bool Shark::updateMain()
{
    updateState();
    destroyInactive(0);
    if (!isSmall)
        mouthCollider.clearCollision();
    return true;
}

s32 Shark::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    type = settings & 0xF;
    isSmall = settings >> SETTING_SMALL_SHIFT & 0xF;
    rushKind = settings >> SETTING_RUSH_KIND_SHIFT & 0xF;
    if (!isSmall) {
        scale.x = SIZE;
        scale.y = SIZE;
        scale.z = SIZE;
        activeCollider.init(this, acConfig, 0);
        centerDistance = 0;
        centerHeight = FX32(8);
        bodyRect.x = 0;
        bodyRect.y = FX32(6);
        bodyRect.halfWidth = FX32(26);
        bodyRect.halfHeight = FX32(8);
        activeCollider.config.rect = bodyRect;
        mouthCollider.init(this, acConfig, 0);
        mouthCollider.link();
        mouthRect.x = 0;
        mouthRect.y = FX32(10);
        mouthRect.halfWidth = FX32(5);
        mouthRect.halfHeight = FX32(5);
        mouthCollider.config.rect = mouthRect;
    } else {
        scale.x = SIZE_SMALL;
        scale.y = SIZE_SMALL;
        scale.z = SIZE_SMALL;
        activeCollider.init(this, smallAcConfig, 0);
        centerDistance = CENTER_DISTANCE_SMALL;
        centerHeight = FX32(4);
    }
    activeCollider.link();
    rotationTranslation.x = 0;
    rotationTranslation.y = FX32(8);
    renderOffset.x = 0;
    renderOffset.y = 0;
    alpha = 255;
    fogFlag = false;
    unk49C = 255;
    position.z = CENTER_Z;

    if (type == TYPE_SPAWNED) {
        direction = settings >> SETTING_DIRECTION_SHIFT & 0xF;
        activeSize.x = 128;
        activeSize.y = 128;
        viewOffset.x = 0;
        viewOffset.y = 0;
        renderSize.x = 128;
        renderSize.y = 256;
    } else if (type == TYPE_FROM_LEFT_EDGE) {
        direction = RIGHT;
        placeAtLeftEdge();
        activeSize.x = 128;
        activeSize.y = 128;
        viewOffset.x = 0;
        viewOffset.y = 0;
        renderSize.x = 128;
        renderSize.y = 256;
    } else {
        direction = getHorizontalDirectionToPlayer(position);
    }
    rotation.y = rotationsY[direction];
    model.init(0, FrameCtrl::LOOPING, FX32(1), 0);
    velocity.x = patrolStartVelocities[direction];
    velocity.y = 0;
    velocity.z = 0;
    startX = position.x;
    swimDirection = direction;
    updateCenter();

    if (type == TYPE_PATROL) {
        switchState(patrolFunction);
    } else {
        if (type == TYPE_FROM_LEFT_EDGE)
            rushKind = RUSH_ROLLING_TO_AND_FRO;
        switchState(rushFunction);
        model.setSpeed(FX32(2));
    }
    return true;
}

void Shark::placeAtLeftEdge()
{
    Player* player = Game::getLocalPlayer();
    s8 playerID = player->linkedPlayerID;
    position.x = Stage::cameraX[playerID] - FX32(32);
    fx32 playerDepth = -(player->getCenterY() + Stage::cameraY[playerID]);
    if (playerDepth >= FX32(96))
        position.y = -FX32(48) - Stage::cameraY[playerID];
    else
        position.y = -FX32(176) - Stage::cameraY[playerID];
}

bool Shark::onPrepareResources()
{
    void* file = FS::Cache::getFile(FILE_MODEL);
    return model.create(file, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool Shark::updateDefeated()
{
    Math::stepFx<s16>(rotation.z, -0x8000, 0x400);
    if (velocity.y < 0)
        Math::stepFx<s16>(rotation.x, -0x1000, 0x2A);
    updateVerticalVelocity();
    applyVelocity();
    model.update();
    destroyInactive(0);
    return true;
}

bool Shark::rushState()
{
    if (updateStep == 0) {
        updateStep++;
        if (rushKind == RUSH_ROLLING_TO_AND_FRO)
            velocity.x = velocitiesRolling[direction];
        else if (rushKind == RUSH_FAST)
            velocity.x = velocitiesFast[direction];
        else
            velocity.x = velocitiesOnSide[direction];
        rollsBack = false;
        targetVelocity.x = 0;
        accelH = swimInDecelerations[rushKind];
        rushStep = RUSH_SWIMS_IN;
        unk5B2 = 0;
        return true;
    }
    if (updateStep == -1)
        return true;

    updateHorizontalVelocity();
    applyVelocity();
    if (rushStep == RUSH_SWIMS_IN) {
        if (velocity.x == targetVelocity.x) {
            rushStep = RUSH_WAITS;
            waitTimer = WAIT_TIME;
            velocity.x = 0;
            accelH = 0;
            rollsOver = false;
            rollDelay = 0;
            if (rushKind == RUSH_ON_ITS_SIDE) {
                rollsOver = true;
                rollAngle = 0;
                rollDelay = ROLL_DELAY;
            } else if (rushKind == RUSH_ROLLING_TO_AND_FRO) {
                waitTimer = WAIT_TIME_ROLLING;
            }
        }
    } else if (rushStep == RUSH_WAITS) {
        if (waitTimer != 0)
            waitTimer--;
        if (waitTimer == FAST_ANIMATION_TIME) {
            animationSpeed = FX32(3);
            model.setSpeed(animationSpeed);
        }
        if (waitTimer == 0) {
            rotation.z = 0;
            rushStep = RUSH_RUSHES;
            accelH = rushDecelerations[rushKind];
            if (rushKind == RUSH_ROLLING_TO_AND_FRO)
                velocity.x = rushVelocitiesRolling[direction];
            else if (rushKind == RUSH_FAST)
                velocity.x = rushVelocitiesFast[direction];
            else
                velocity.x = rushVelocitiesOnSide[direction];
            targetVelocity.x = velocity.x;
        }
    } else {
        slowAnimation(FX32(0.0625));
        if (rollDelay != 0)
            rollDelay--;
        if (rollsOver) {
            if (rollDelay == 0) {
                rollAngle += ROLL_OVER_STEP;
                if ((u32)rollAngle >= ON_ITS_SIDE) {
                    rollAngle = ON_ITS_SIDE;
                    waitTimer = 0;
                    rollsOver = false;
                }
                rotation.z = rollAngle;
            }
            updateRolledRects();
        } else if (rushKind == RUSH_ROLLING_TO_AND_FRO) {
            roll(-rollLimits[rushKind], rollLimits[rushKind]);
        } else if (rushKind == RUSH_ON_ITS_SIDE) {
            roll(ROLL_MIN_ON_SIDE, ROLL_MAX_ON_SIDE);
            updateRolledRects();
        }

        if (direction != RIGHT) {               // it gets slower, down to one of these
            bool rolled = rollAngle == ON_ITS_SIDE;
            fx32 slowest;
            if (rushKind == RUSH_ROLLING_TO_AND_FRO)
                slowest = rolled ? velocitiesFast[direction] : velocitiesRolling[direction];
            else if (rushKind == RUSH_FAST)
                slowest = rolled ? rolledVelocitiesFast[direction] : velocitiesFast[direction];
            else
                slowest = rolled ? velocitiesRolling[direction] : velocitiesOnSide[direction];
            targetVelocity.x = Math::atMost(targetVelocity.x + accelH, slowest);
        }
    }
    model.update();
    return true;
}

bool Shark::patrolState()
{
    if (updateStep == 0) {
        updateStep++;
        isTurning = false;
    } else if (updateStep != -1) {
        if (updateSwimSpeed()) {
            direction ^= 1;
            isTurning = true;
        }
        applyVelocity();
        if (isTurning) {
            if (rotateToTarget(const_cast<s16*>(rotationsY), const_cast<s16*>(turnSteps)))
                isTurning = false;
            updateCenter();
        }
        model.update();
    }
    return true;
}

void Shark::slowAnimation(fx32 step)
{
    animationSpeed -= step;
    if (animationSpeed <= FX32(1))
        animationSpeed = FX32(1);
    model.setSpeed(animationSpeed);
}

bool Shark::updateSwimSpeed()
{
    fx32 fastest = patrolVelocities[swimDirection];
    if (swimDirection != RIGHT) {
        if (position.x > startX - patrolDistance) {
            velocity.x -= patrolAccel;
            if (velocity.x < fastest)
                velocity.x = fastest;
            return false;
        }
        velocity.x += patrolAccel;
        if (velocity.x < 0)
            return false;
    } else {
        if (position.x < startX + patrolDistance) {
            velocity.x += patrolAccel;
            if (velocity.x > fastest)
                velocity.x = fastest;
            return false;
        }
        velocity.x -= patrolAccel;
        if (velocity.x > 0)
            return false;
    }
    velocity.x = 0;
    swimDirection ^= 1;
    return true;
}

void Shark::updateRolledRects()
{
    u16 angle = rotation.z;
    if (angle > 0x8000)
        angle = 0x10000 - angle;
    bodyRect.y = FX32(8) - FX_Mul(angle, FX32(2));
    activeCollider.config.rect = bodyRect;
    mouthRect.y = FX32(10) - FX_Mul(angle, FX32(3));
    mouthCollider.config.rect = mouthRect;
}

void Shark::onBlueShellHit()
{
    die();
}

void Shark::onGroundPound()
{
    die();
}

void Shark::onSlidingHit()
{
    die();
}

void Shark::onEntityHit()
{
    die();
}

void Shark::onMegaKicked()
{
    die();
}

void Shark::onMegaHit()
{
    Game::addMegaDestructionScore(linkedPlayerID, 10);
    die();
}

void Shark::onStarmanHit()
{
    die();
}

void Shark::onFireballHit()
{
    collisionDirection = direction;
    StageEntity::onFireballHit();
    accelV = FX32(-0.0625);
    targetVelocity.y = FX32(-1);
    velocity.x = defeatedVelocities[direction ^ 1];
    unlinkMouth();
}

void Shark::damagePlayer(ActiveCollider& self, Player& player)
{
    if (player.isUnhurtable() || player.getShellState() == SHELL_IDLE)
        return;
    player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

void Shark::die()
{
    collisionDirection = direction;
    StageEntity::onStarmanHit();
    accelV = FX32(-0.0625);
    targetVelocity.y = FX32(-1);
    velocity.x = defeatedVelocities[direction ^ 1];
    unlinkMouth();
}

void Shark::unlinkMouth()
{
    if (!isSmall)
        mouthCollider.unlink();
}

bool Shark::updateState()
{
    if (updateFunction == NULL)
        switchState(patrolFunction);
    return (this->**updateFunction)();
}

bool Shark::switchState(const StateFunction& function)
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

bool Shark::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* Shark::construct()
{
    return new Shark;
}

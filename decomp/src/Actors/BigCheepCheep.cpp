// ov067
#include "Actors/BigCheepCheep.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum {
    FILE_ANIMATION = 0x4BE,
    FILE_MODEL = 0x4BF
};

enum { SWING_INTERVAL = 8, LOOK_COOLDOWN = 8 };

#define SIZE 0x4330                         // 4.2
#define GRAVITY FX32(-0.0625)
#define SURFACE_DISTANCE FX32(48)
#define SIGHT_HEIGHT FX32(96)               // up and down from it
#define CHASE_LENGTH FX32(96)               // the player is too far away then

const u16 BigCheepCheep::paletteOffsets[2] = { 0, 0x20 };
const s16 BigCheepCheep::rotationsY[2] = { 0x4000, -0x4000 };
const fx32 BigCheepCheep::chaseRanges[2] = { FX32(104), FX32(-104) };
const fx32 BigCheepCheep::swingLimits[2] = { FX32(-0.25), FX32(0.25) };
const fx32 BigCheepCheep::swingSteps[2] = { FX32(-0.0625), FX32(0.0625) };
const fx32 BigCheepCheep::slowSwingSteps[2] = { FX32(-0.0078125), FX32(0.0078125) };
const fx32 BigCheepCheep::slowVelocitiesX[2] = { FX32(0.25), FX32(-0.25) };
const fx32 BigCheepCheep::velocitiesX[2] = { FX32(0.5), FX32(-0.5) };
const fx32 BigCheepCheep::slowSwingLimits[2] = { FX32(-0.0625), FX32(0.0625) };
const AcConfig BigCheepCheep::acConfig = {
    { 0, 0, FX32(22), FX32(22) }, GROUP_CHASER, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL),
    AC_BIT(ATTACK_FIREBALL) | AC_BIT(ATTACK_STARMAN) | AC_BIT(ATTACK_ENTITY), 0, damagePlayerCallback
};

const BigCheepCheep::StateFunction BigCheepCheep::swimFunction = &BigCheepCheep::swimState;
const BigCheepCheep::StateFunction BigCheepCheep::chaseFunction = &BigCheepCheep::chaseState;

const ActorProfile BigCheepCheep::profile = { BigCheepCheep::construct, 0x1D, 0x29, BigCheepCheep::loadResources };

u16 BigCheepCheep::paletteBase;

inline void BigCheepCheep::swimAhead(const fx32* velocities)
{
    velocity.x = velocities[direction];
    velocity.y = 0;
    velocity.z = 0;
}

inline void BigCheepCheep::swing(const fx32* steps, const fx32* limits)
{
    u8 up = swingCount & 1;
    velocity.y += steps[up];
    if (velocity.y == limits[up])
        swingCount++;
}

inline s16 BigCheepCheep::getTilt(const Vec3& way) const
{
    if (direction != RIGHT)
        return Math::atan2(way.x, -way.y) + 0x4000;
    return Math::atan2(way.x, way.y) - 0x4000;
}

inline bool BigCheepCheep::tiltToVelocity(s16 step)
{
    Vec3 way(velocity);
    way.z = 0;
    way = normalizeSafe(way);
    return Math::stepFx<s16>(rotation.x, getTilt(way), step);
}

inline void BigCheepCheep::knockOut(u8 side)
{
    targetVelocity.y = FX32(-1);
    defeat(velocitiesX[side], FX32(1.5), GRAVITY, 0);
}

s32 BigCheepCheep::onDestroy()
{
    return true;
}

void BigCheepCheep::onCleanupResources()
{
    clearRowInUse(row);
}

void BigCheepCheep::preRender3D()
{
    model.getMaterialData(0)->texPlttBase = paletteBase + paletteOffsets[palette];
#ifdef NSMB_PC
    PC_modelVariant = palette;
#endif
}

bool BigCheepCheep::updateMain()
{
    updateState();
    destroyInactive(0);
    countDown(manualTimerA);
    return true;
}

s32 BigCheepCheep::onCreate()
{
    type = settings & SETTING_TYPE;
    slow = settings >> SETTING_SLOW_SHIFT & 0xF;
    centerOffset.x = 0;
    centerOffset.y = FX32(6);
    centerOffset.z = 0;
    if (type == TYPE_LEFTWARDS && getHorizontalDirectionToPlayer(position) == RIGHT)
        return 0;
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    scale.x = SIZE;
    scale.y = SIZE;
    scale.z = SIZE;
    activeCollider.shape = ActiveCollider::ROUND;
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    rotationTranslation.x = 0;
    rotationTranslation.y = 0;
    renderOffset.x = 0;
    renderOffset.y = 0;
    alpha = 255;
    fogFlag = false;
    unk49C = 0xFF;
    row = -((position.y + FX32(16)) >> 12) >> 4;
    setRowInUse(row);
    model.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = rotationsY[direction];
    if (slow != 0)
        swimAhead(slowVelocitiesX);
    else
        swimAhead(velocitiesX);
    swingCount = 0;
    chaseStep = CHASE_LOOKING;
    palette = 0;
    if (type == TYPE_LEFTWARDS) {
        switchState(swimFunction);
    } else if (type == TYPE_CHASING) {
        palette = 1;
        slow = false;
        swimAhead(velocitiesX);
        switchState(chaseFunction);
    } else {
        switchState(swimFunction);
    }
    return 1;
}

bool BigCheepCheep::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool BigCheepCheep::chaseState()
{
    if (updateStep == 0) {
        updateStep++;
        chaseCooldown = 0;
        return true;
    }
    if (updateStep == -1)
        return true;

    Player& player = *getClosestPlayer(NULL, NULL);
    if (chaseStep == CHASE_LOOKING || chaseStep == CHASE_TURNING_BACK) {
        countDown(chaseCooldown);
        if (chaseStep == CHASE_TURNING_BACK && tiltToVelocity(0x100))
            chaseStep = CHASE_LOOKING;

        Vec3 high(0, position.y - SIGHT_HEIGHT, 0);     // the corners of what it sees
        Vec3 low(0, position.y + SIGHT_HEIGHT, 0);
        if (direction == RIGHT) {
            high.x = position.x + chaseRanges[direction];
            low.x = position.x;
        } else {
            low.x = position.x + chaseRanges[direction];
            high.x = position.x;
        }
        const Vec3& place = player.position;
        if (high.x >= place.x && low.x <= place.x && high.y <= place.y && low.y >= place.y && chaseCooldown == 0) {
            chaseStep = CHASE_RUSHING;
            model.init(0, FrameCtrl::LOOPING, FX32(2), 0);
        }
        swimState();
        stayBelowSurface();
        return true;
    }

    Vec3 target(player.position);
    fx32 x = target.x - position.x;
    fx32 y = target.y - position.y;
    Math::stepFx<s16>(rotation.x, getTilt(Vec3(x, y, 0)), 0x100);
    Vec3 way = Vec3::sub(target, position);
    way.z = 0;
    way = normalizeSafe(way);
    way *= FX32(0.75);
    velocity.x = way.x;
    velocity.y = way.y;
    velocity.z = 0;
    applyVelocity();
    Vec2 distance(MATH_ABS(target.x - position.x), MATH_ABS(target.y - position.y));
    if (distance.x < FX32(2) && distance.y < FX32(2)) {
        chaseCooldown = LOOK_COOLDOWN;
        chaseStep = CHASE_TURNING_BACK;
    }
    stayBelowSurface();
    if (direction == RIGHT) {                           // it doesn't turn around
        if (position.x >= target.x)
            chaseStep = CHASE_TURNING_BACK;
        if (position.x + CHASE_LENGTH < target.x)
            chaseStep = CHASE_TURNING_BACK;
    } else {
        if (position.x < target.x)
            chaseStep = CHASE_TURNING_BACK;
        if (position.x - CHASE_LENGTH >= target.x)
            chaseStep = CHASE_TURNING_BACK;
    }
    if (chaseStep == CHASE_TURNING_BACK) {
        swimAhead(velocitiesX);
        swingCount = 0;
        model.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
    }
    model.frameController.update();
    return true;
}

bool BigCheepCheep::swimState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (Game::actorTimer % SWING_INTERVAL == 0) {
            if (slow != 0)
                swing(slowSwingSteps, slowSwingLimits);
            else
                swing(swingSteps, swingLimits);
        }
        if (chaseStep == CHASE_LOOKING)
            tiltToVelocity(0x40);
        applyVelocity();
        model.frameController.update();
    }
    return true;
}

void BigCheepCheep::onFireballHit()
{
    activeCollider.unlink();
    spawnCoin();
    getScorePointsRegular(1, 0, FX32(24), linkedPlayerID);
    SND::playSFX(SFX_HIT, &position);
    knockOut(direction);
}

void BigCheepCheep::onEntityHit()
{
    activeCollider.unlink();
    knockOut(direction);
}

void BigCheepCheep::onStarmanHit()
{
    StageEntity::onStarmanHit();
    targetVelocity.y = FX32(-1);
    velocity.y = FX32(1.5);
    accelV = GRAVITY;
}

void BigCheepCheep::onBlockHit()
{
    activeCollider.unlink();
    knockOut(blockHitDirection);
    SND::playSFX(SFX_HIT, &position);
}

void BigCheepCheep::damagePlayer(ActiveCollider& self, Player& player)
{
    if (player.isUnhurtable() || player.getShellState() == SHELL_IDLE)
        return;
    player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

bool BigCheepCheep::stayBelowSurface()
{
    fx32 highestY = Stage::liquidPosition[Game::localPlayerID] - SURFACE_DISTANCE;
    if (position.y < highestY)
        return false;
    position.y = highestY;
    return true;
}

bool BigCheepCheep::updateState()
{
    if (updateFunction == NULL)
        switchState(swimFunction);
    return (this->**updateFunction)();
}

bool BigCheepCheep::switchState(const StateFunction& function)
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

bool BigCheepCheep::loadResources()
{
    void* file = FS::Cache::loadFile(FILE_MODEL, false);
    if (file != NULL) {
        NNSG3dResMdl* model = NNS_G3dGetMdlByIdx(NNS_G3dGetMdlSet(file), 0);
        paletteBase = NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(model), 0)->texPlttBase;
    }
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* BigCheepCheep::construct()
{
    return new BigCheepCheep;
}

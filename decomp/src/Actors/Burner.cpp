// ov101
#include "Actors/Burner.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_SHORT_FLAME = 0x4E2,
    FILE_LONG_FLAME = 0x4E3,
    FILE_FLAME_ANIMATION = 0x4E4,
    FILE_NOZZLE = 0x502
};

enum {
    SFX_FLAME_STARTS = 0x86,
    SFX_FLAME_BURNS = 0x87
};

enum { PARTICLE_SMOKE = 0x6A };

enum { TILESET_WITHOUT_PAUSE = 0x2F };      // with it, they go on while the stage stands still

enum {                                      // frames
    BURN_TIME = 90,
    PAUSE_TIME = 120,
    SMOKE_TIME = 45                         // before it burns again
};

#define NOZZLE_Z FX32(256)
#define GROWTH FX32(0.1171875)              // of the flame's size, in a frame
#define LEAST_SIZE FX32(0.0625)

// The middle of the flame, from the nozzle's position, and half its size.
#define BURNER_CONFIG(x, y, halfWidth, halfHeight) \
    { { x, y, halfWidth, halfHeight }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER), 0, 0, activeCallback }

const s16 Burner::flameRotations[BURNER_FACING_COUNT] = { 0, -0x8000, 0x4000, -0x4000 };
const s16 Burner::nozzleRotations[BURNER_FACING_COUNT] = { 0, 0, 0x4000, 0x4000 };
const ColliderInfo Burner::colliderInfo = { FX32(-8), FX32(8), FX32(8), FX32(-8), NULL, NULL, NULL };
const VecFx32 Burner::flameOffsets[BURNER_FACING_COUNT] = {
    { FX32(8), 0, 0 }, { FX32(-8), 0, 0 }, { 0, FX32(8), 0 }, { 0, FX32(-8), 0 }
};
const AcConfig Burner::acConfigs[BURNER_FACING_COUNT] = {
    BURNER_CONFIG(FX32(28), 0, FX32(20), FX32(5)),
    BURNER_CONFIG(FX32(-28), 0, FX32(20), FX32(5)),
    BURNER_CONFIG(0, FX32(28), FX32(5), FX32(20)),
    BURNER_CONFIG(0, FX32(-32), FX32(5), FX32(24))
};
const s16 TimedBurner::flameRotations[BURNER_FACING_COUNT] = { 0, -0x8000, 0x4000, -0x4000 };
const s16 TimedBurner::nozzleRotations[BURNER_FACING_COUNT] = { 0, 0, 0x4000, 0x4000 };
const fx16 TimedBurner::smokeDirections[BURNER_FACING_COUNT][3] = {
    { FX32(1), 0, 0 }, { FX32(-1), 0, 0 }, { 0, FX32(1), 0 }, { 0, FX32(-1), 0 }
};
const ColliderInfo TimedBurner::colliderInfo = { FX32(-8), FX32(8), FX32(8), FX32(-8), NULL, NULL, NULL };
const VecFx32 TimedBurner::flameOffsets[BURNER_FACING_COUNT] = {
    { FX32(8), 0, 0 }, { FX32(-8), 0, 0 }, { 0, FX32(8), 0 }, { 0, FX32(-8), 0 }
};
const AcConfig TimedBurner::acConfigs[BURNER_FACING_COUNT] = {
    BURNER_CONFIG(FX32(56), 0, FX32(48), FX32(5)),
    BURNER_CONFIG(FX32(-56), 0, FX32(48), FX32(5)),
    BURNER_CONFIG(0, FX32(56), FX32(5), FX32(48)),
    BURNER_CONFIG(0, FX32(-56), FX32(5), FX32(48))
};

const ActorProfile Burner::profile = { Burner::construct, 0xEA, 0xC5, Burner::loadResources };
const ActorProfile TimedBurner::profile = { TimedBurner::construct, 0xEB, 0xC6, TimedBurner::loadResources };

static inline void drawAt(Model& model, const Vec3& place, const Vec3s& angles, const Vec3& scale)
{
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateZ(Game::modelMatrix, angles.z);
    model.drawAt(Game::modelMatrix, &scale);
}

static inline void burnPlayer(ActiveCollider& self, ActiveCollider& other)
{
    if (other.owner->actorType == ACTOR_PLAYER)
        static_cast<Player*>(other.owner)->dealDamage(*self.owner, 0, FX32(4), DAMAGE_HIT);
}

bool Burner::burnState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        flameAnimation.update();
        SND::playSFXContinuous(SFX_FLAME_BURNS, &position);
    }
    return true;
}

bool Burner::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&Burner::burnState, NULL);
    return (this->*updateFunction)(arg);
}

bool Burner::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    lastFunction = updateFunction;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool Burner::updateMain()
{
    updateState(NULL);
    destroyInactive(0);
    collider.updatePosition();
    return true;
}

s32 Burner::onRender()
{
    Vec3 place(position.x + flameOffsets[facing].x, position.y + flameOffsets[facing].y,
               position.z + flameOffsets[facing].z);
    Vec3s angles = rotation;
    wrapPosition(place, &angles, false);
    drawAt(flameModel, place, angles, scale);

    place = position;
    angles = nozzleRotation;
    wrapPosition(place, &angles, false);
    drawAt(nozzleModel, place, angles, nozzleScale);
    return 1;
}

s32 Burner::onCreate()
{
    s8 way = facing;
    if (!prepareResourcesSafe(0x60, Memory::gameHeapPtr))
        return 0;
    activeSize.x = 80;
    activeSize.y = 80;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 80;
    renderSize.y = 80;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    position.z = NOZZLE_Z;
    rotation.x = 0;
    rotation.y = 0;
    rotation.z = flameRotations[way];
    nozzleScale.x = FX32(1);
    nozzleScale.y = FX32(1);
    nozzleScale.z = FX32(1);
    nozzleRotation.x = 0;
    nozzleRotation.y = 0;
    nozzleRotation.z = nozzleRotations[way];
    activeCollider.init(this, acConfigs[way], LAYER_FRONT);
    activeCollider.link();
    collider.init(this, colliderInfo, 0, 0, NULL);
    collider.link();
    return 1;
}

bool Burner::onPrepareResources()
{
    if (!flameModel.create(FS::Cache::getFile(FILE_SHORT_FLAME), 0, 0))
        return false;
    if (!flameAnimation.createCtrl(&flameModel.renderObj, FS::Cache::getFile(FILE_FLAME_ANIMATION), 0, NULL))
        return false;
    return nozzleModel.create(FS::Cache::getFile(FILE_NOZZLE), 0, 0);
}

Burner::~Burner()
{
}

Burner::Burner()
{
    updateFunction = NULL;
    lastFunction = NULL;
    facing = getFacing(settings);
}

s8 Burner::getFacing(u32 settings)
{
    return settings & BURNER_SETTING_FACING;
}

void Burner::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    burnPlayer(self, other);
}

bool Burner::loadResources()
{
    FS::Cache::loadFile(FILE_SHORT_FLAME, false);
    FS::Cache::loadFile(FILE_NOZZLE, false);
    FS::Cache::loadFile(FILE_FLAME_ANIMATION, false);
    return true;
}

Object* Burner::construct()
{
    return new Burner;
}

void TimedBurner::updateHitboxDown()
{
    const FxRect& full = acConfigs[BURNER_DOWN].rect;
    activeCollider.config.rect.y = FX_Mul(full.y, scale.x);
    activeCollider.config.rect.halfWidth = FX_Mul(full.halfWidth, scale.x);
    activeCollider.config.rect.halfHeight = FX_Mul(full.halfHeight, scale.x);
}

void TimedBurner::updateHitboxUp()
{
    const FxRect& full = acConfigs[BURNER_UP].rect;
    activeCollider.config.rect.y = FX_Mul(full.y, scale.x);
    activeCollider.config.rect.halfWidth = FX_Mul(full.halfWidth, scale.x);
    activeCollider.config.rect.halfHeight = FX_Mul(full.halfHeight, scale.x);
}

void TimedBurner::updateHitboxLeft()
{
    const FxRect& full = acConfigs[BURNER_LEFT].rect;
    activeCollider.config.rect.x = FX_Mul(full.x, scale.x);
    activeCollider.config.rect.halfWidth = FX_Mul(full.halfWidth, scale.x);
    activeCollider.config.rect.halfHeight = FX_Mul(full.halfHeight, scale.x);
}

void TimedBurner::updateHitboxRight()
{
    const FxRect& full = acConfigs[BURNER_RIGHT].rect;
    activeCollider.config.rect.x = FX_Mul(full.x, scale.x);
    activeCollider.config.rect.halfWidth = FX_Mul(full.halfWidth, scale.x);
    activeCollider.config.rect.halfHeight = FX_Mul(full.halfHeight, scale.x);
}

bool TimedBurner::burnState(void*)
{
    if (updateStep == -1)
        return true;
    if (updateStep == 0) {
        updateStep++;
        timer = BURN_TIME;
        return true;
    }
    if (updateStep == STEP_IGNITES) {
        updateStep++;
        SND::playSFX(SFX_FLAME_STARTS, &position);
    }
    if (Math::tick(timer) != 0 && !(Stage::endFlags & Stage::END_ANY_PLAYER)) {
        scale.x += GROWTH;
        if (scale.x > FX32(1))
            scale.x = FX32(1);
        scale.y = scale.x;
    } else {
        scale.x -= GROWTH;
        if (scale.x < LEAST_SIZE) {
            scale.x = LEAST_SIZE;
            switchState(&TimedBurner::pauseState, NULL);
        }
        scale.y = scale.x;
    }
    switch (facing) {
    case BURNER_UP:
        updateHitboxUp();
        break;
    case BURNER_DOWN:
        updateHitboxDown();
        break;
    case BURNER_LEFT:
        updateHitboxLeft();
        break;
    case BURNER_RIGHT:
    default:
        updateHitboxRight();
        break;
    }
    activeCollider.processSingle();
    return true;
}

bool TimedBurner::pauseState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        timer = PAUSE_TIME;
    } else if (updateStep != -1) {
        if (Stage::endFlags & Stage::END_ANY_PLAYER)
            return true;
        if (timer < SMOKE_TIME) {
            const VecFx32& offset = flameOffsets[facing];
            Vec3 place(position.x + offset.x, position.y + offset.y, position.z);
            smokeEmitter = Particle::Handler::runEmitter(smokeEmitter, PARTICLE_SMOKE, place, &smokeDirection, NULL, NULL,
                                                         NULL);
        }
        if (Math::tick(timer) == 0)
            switchState(&TimedBurner::burnState, NULL);
    }
    return true;
}

bool TimedBurner::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&TimedBurner::pauseState, NULL);
    return (this->*updateFunction)(arg);
}

bool TimedBurner::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    lastFunction = updateFunction;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool TimedBurner::updateMain()
{
    updateState(NULL);
    destroyInactive(0);
    flameAnimation.update();
    collider.updatePosition();
    return true;
}

s32 TimedBurner::onRender()
{
    Vec3 place = position;
    Vec3s angles = nozzleRotation;
    wrapPosition(place, &angles, false);
    drawAt(nozzleModel, place, angles, nozzleScale);

    if (isInState(&TimedBurner::burnState)) {
        const VecFx32& offset = flameOffsets[facing];
        place.x = position.x + offset.x;
        place.y = position.y + offset.y;
        place.z = position.z + offset.z;
        angles = rotation;
        wrapPosition(place, &angles, false);
        drawAt(flameModel, place, angles, scale);
    }
    return 1;
}

s32 TimedBurner::onCreate()
{
    s8 way = facing;
    if (!prepareResourcesSafe(0x60, Memory::gameHeapPtr))
        return 0;
    activeSize.x = 176;
    activeSize.y = 176;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 176;
    renderSize.y = 176;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    position.z = NOZZLE_Z;
    unk5E0 = 1;
    rotation.x = 0;
    rotation.y = 0;
    rotation.z = flameRotations[way];
    nozzleScale.x = FX32(1);
    nozzleScale.y = FX32(1);
    nozzleScale.z = FX32(1);
    nozzleRotation.x = 0;
    nozzleRotation.y = 0;
    nozzleRotation.z = nozzleRotations[way];
    smokeEmitter = 0;
    smokeDirection.x = smokeDirections[way][0];
    smokeDirection.y = smokeDirections[way][1];
    smokeDirection.z = smokeDirections[way][2];
    activeCollider.init(this, acConfigs[way], LAYER_FRONT);
    collider.init(this, colliderInfo, 0, 0, NULL);
    collider.link();
    switchState(&TimedBurner::burnState, NULL);
    if (Stage::stageBlocks.header->tilesetTheme[0] == TILESET_WITHOUT_PAUSE)
        forceUpdate = true;
    return 1;
}

bool TimedBurner::onPrepareResources()
{
    if (!flameModel.create(FS::Cache::getFile(FILE_LONG_FLAME), 0, 0))
        return false;
    if (!flameAnimation.createCtrl(&flameModel.renderObj, FS::Cache::getFile(FILE_FLAME_ANIMATION), 0, NULL))
        return false;
    return nozzleModel.create(FS::Cache::getFile(FILE_NOZZLE), 0, 0);
}

TimedBurner::~TimedBurner()
{
}

TimedBurner::TimedBurner()
{
    updateFunction = NULL;
    lastFunction = NULL;
    facing = getFacing(settings);
}

s8 TimedBurner::getFacing(u32 settings)
{
    return settings & BURNER_SETTING_FACING;
}

void TimedBurner::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    burnPlayer(self, other);
}

bool TimedBurner::loadResources()
{
    FS::Cache::loadFile(FILE_LONG_FLAME, false);
    FS::Cache::loadFile(FILE_NOZZLE, false);
    FS::Cache::loadFile(FILE_FLAME_ANIMATION, false);
    return true;
}

Object* TimedBurner::construct()
{
    return new TimedBurner;
}

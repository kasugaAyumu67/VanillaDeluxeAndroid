// ov054
#include "Actors/FlyingBlock.hpp"
#include "Actors/FlyingBlockParts.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/Particle.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_HIT_BLOCK_MODEL = 0x529 };
enum { OBJECT_QUESTION_SWITCH = 0xF2 };
enum { SFX_SWITCH_APPEARS = 7 };
enum { WAVE_SPEED = 0x200 };
enum { ALPHA_MAX = 31 };
enum { NEW_SWITCH_SETTINGS = 0x10000100 };

enum Surroundings {                         // what updateSurroundings() finds, bits
    SURROUNDING_CEILING = 1,
    SURROUNDING_GROUND = 2,
    SURROUNDING_WALL_RIGHT = 4,
    SURROUNDING_WALL_LEFT = 8
};

#define EFFECT_Z FX32(512)

const u16 FlyingBlock::switchObjectIDs[SWITCH_COUNT] = { 0x6B, 0x42, 0x6C };
const CollisionMgr::PointSensor FlyingBlock::topSensor(CollisionMgr::SENSOR_DONT_MOVE, 0, FX32(32));
const CollisionMgr::PointSensor FlyingBlock::sideSensor(CollisionMgr::SENSOR_DONT_MOVE, FX32(24), FX32(8));
const s32 FlyingBlock::turnTimes[3] = { 0, 384, 409 };
const CollisionMgr::PointSensor FlyingBlock::bottomSensor(CollisionMgr::SENSOR_DONT_MOVE, 0, FX32(-16));
const ActorProfile FlyingBlock::profile = { FlyingBlock::construct, 0x104, 0x104, FlyingBlock::loadResources };

bool FlyingBlock::playerCollision(ActiveCollider& self, ActiveCollider& other)
{
    return true;
}

void FlyingBlock::damagePlayer(ActiveCollider& self, Player& player)
{
}

s32 FlyingBlock::onDestroy()
{
    collider.unlink();
    if (isByHands())
        Stage::phantomHandsTargetEnabled = false;
    if (!broken && switchGUID != 0) {
        Base* object = ProcessManager::getObjectByID(switchGUID);
        if (object != NULL)
            object->destroy();
    }
    return 1;
}

void FlyingBlock::onCleanupResources()
{
}

s32 FlyingBlock::onRender()
{
    if (shown != true)
        return 1;
    Vec3 place(position.x, position.y, position.z);
    Model* model;
    if (updateFunction == &FlyingBlock::flyingState) {
        model = &flyingModel;
    } else if (updateFunction == &FlyingBlock::hopState) {
        place.y += FX32(8);
        model = &hitModel;
    } else {
        place.y += FX32(8);
        model = &usedModel;
    }
    placeFlyingBlock(*model, place, rotation);
    if (fadesIn) {
        NNSi_G3dModifyPolygonAttrMask(model->data, true, GX_POLYGON_ATTR_ALPHA_MASK);
        NNS_G3dMdlSetMdlAlphaAll(model->data, alpha);
    }
    model->render(&scale);
    return 1;
}

void FlyingBlock::updateHandsTarget()
{
    Stage::phantomHandsTarget.x = position.x;
    Stage::phantomHandsTarget.y = position.y + FX32(12);
    Stage::phantomHandsTarget.z = position.z;
    Stage::phantomHandsTargetEnabled = true;
}

// The hands have nothing to bring any more, and this one's don't come again.
inline void FlyingBlock::releaseHands()
{
    u32 hands = settings >> SETTING_HANDS_SHIFT & 0xF;
    Stage::phantomHandsTargetEnabled = false;
    Stage::phantomHandsDisableMask = hands != 0 ? 1 << hands : 0;
}

bool FlyingBlock::updateMain()
{
    updateState(0);
    if (!shown)
        updateHandsTarget();
    if (touchTimer <= 0) {
        if (collider.collisionResult & CollisionMgr::BLOCK_DESTROYED) {
            if (Stage::actorFreezeFlag & ACTOR_CATEGORY_ENTITIES)
                return true;
            breakFlyingBlock(*this);
            if (hasSwitch())
                releaseItem(HIT_DOWN);
            broken = true;
            collider.unlink();
            if (isByHands()) {
                if (hasSwitch()) {
                    Stage::phantomHandsTargetEnabled = false;
                    destroy(false);
                } else {
                    releaseHands();
                    destroy(true);
                }
            } else {
                destroy(true);
            }
            return true;
        }
        collider.updatePosition();
    } else {
        updateTouchTimer(*this);
    }
    destroyInactive(0);
    return true;
}

void FlyingBlock::sideCallback(StageActor& self, StageActor& other)
{
    FlyingBlock& block = static_cast<FlyingBlock&>(self);
    if (block.touchTimer > 0)
        return;
    if (other.id == OBJECT_PLAYER) {
        Player& player = static_cast<Player&>(other);
        if (player.getShellState() == SHELL_SLIDING)
            block.hit(HIT_UP);
        block.updateSurroundings();         // for nothing
        squeezePlayer(block, player);
    } else if (isShellActor(other) && other.linkedPlayerID >= 0) {
        block.hit(HIT_UP);
    }
}

void FlyingBlock::topCallback(StageActor& self, StageActor& other)
{
    touchFlyingBlockTop(static_cast<FlyingBlock&>(self), other);
}

void FlyingBlock::bottomCallback(StageActor& self, StageActor& other)
{
    touchFlyingBlockBottom(static_cast<FlyingBlock&>(self), other);
}

u32 FlyingBlock::updateSurroundings()
{
    u32 found = 0;
    if (surroundings.updateTopSensor(CollisionMgr::NOTHING))
        found |= SURROUNDING_CEILING;
    if (surroundings.updateBottomSensor(false))
        found |= SURROUNDING_GROUND;
    CollisionMgr::Result side = surroundings.updateSideSensors(flightSpeed != 0 ? &flightSpeed : NULL,
                                                               (CollisionMgr::SensorFlags)0);
    if (side & CollisionMgr::WALL_ANY_RIGHT)
        found |= SURROUNDING_WALL_RIGHT;
    if (side & CollisionMgr::WALL_ANY_LEFT)
        found |= SURROUNDING_WALL_LEFT;
    return found;
}

void FlyingBlock::initCollider()
{
    initFlyingBlockCollider(*this);
}

s32 FlyingBlock::onCreate()
{
    tile.x = position.x >> 12;
    tile.y = -(position.y >> 12);
    if (Stage::stageLayout->isTileCleared((u16)tile.x, (u16)tile.y))
        return 0;
    if (!prepareResourcesSafe(0x60, Memory::gameHeapPtr))
        return 0;
    startFlight(*this);
    item = settings & SETTING_ITEM;
    wavePhase = 0;
    flightPosition.x = position.x;
    flightPosition.y = position.y;
    flightPosition.z = position.z;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    initCollider();
    surroundings.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    letsThrough = false;
    fadesIn = false;
    switchGUID = 0;
    initTurnTimer(*this);
    activeSize.x = 256;
    activeSize.y = 96;
    viewOffset.x = 0;
    viewOffset.y = 16;
    renderSize.x = 0;
    renderSize.y = 0;
    broken = false;
    if (isByHands()) {
        shown = false;
        updateHandsTarget();
        if (hasSwitch()) {
            // Another one of these brought a switch before.
            Base* object = ProcessManager::getNextObjectByObjectID(OBJECT_QUESTION_SWITCH, NULL);
            if (object != NULL)
                object->destroy();
        }
    } else {
        shown = true;
    }
    switchState(&FlyingBlock::flyingState, 1);
    return 1;
}

bool FlyingBlock::releaseItem(s32 hitSettings)
{
    if (updateFunction != &FlyingBlock::flyingState)
        return false;
    Vec3 place;
    Vec3 effectPlace;
    if (hasSwitch()) {
        if (hitSettings == HIT_UP) {
            place.x = position.x;
            place.y = position.y + FX32(16);
            place.z = position.z + FX32(16);
            effectPlace.x = position.x;
            effectPlace.y = position.y + FX32(24);
            effectPlace.z = EFFECT_Z;
        } else if (hitSettings == HIT_DOWN) {
            place.x = position.x;
            place.y = position.y - FX32(16);
            place.z = position.z + FX32(16);
            effectPlace.x = position.x;
            effectPlace.y = position.y - FX32(24);
            effectPlace.z = EFFECT_Z;
        }

        // As if it was made from the area's file, with this block's events.
        Stage::eventData[0] = events.first;
        Stage::eventData[1] = events.second;
        Stage::spawningEvents = 0;
        if (Stage::eventData[0] != 0)
            Stage::spawningEvents |= 1ULL << (Stage::eventData[0] - 1);
        if (Stage::eventData[1] != 0)
            Stage::spawningEvents |= 1ULL << (Stage::eventData[1] - 1);
        u32 switchSettings = (settings >> SETTING_SWITCH_SHIFT & 0xF) << 16 | NEW_SWITCH_SETTINGS;
        u16 switchID = switchObjectIDs[item - ITEM_FIRST_SWITCH];
        StageEntity* entity = Stage::spawnStageObject(switchID, switchSettings, &place);
        if (entity == NULL)
            return false;
        Particle::Handler::createBigSmokePuff(effectPlace);
        SND::playSFX(SFX_SWITCH_APPEARS, &place);
        entity->events.first = Stage::eventData[0];
        entity->events.second = Stage::eventData[1];
        entity->eventMask = Stage::spawningEvents;
        switchGUID = entity->guid;
    } else {
        if (hitSettings == HIT_UP) {
            place.x = position.x;
            place.y = position.y + FX32(3);
            place.z = position.z + FX32(16);
            effectPlace.x = position.x;
            effectPlace.y = position.y + FX32(24);
            effectPlace.z = EFFECT_Z;
        } else if (hitSettings == HIT_DOWN) {
            place.x = position.x;
            place.y = position.y;
            place.z = position.z + FX32(16);
            effectPlace.x = position.x;
            effectPlace.y = position.y - FX32(24);
            effectPlace.z = EFFECT_Z;
        }
        if (!shown)
            Particle::Handler::createBigSmokePuff(effectPlace);
        dropItem(place, item, playerID, hitSettings, false, true);
    }
    return true;
}

bool FlyingBlock::hit(s32 hitSettings)
{
    if (item == ITEM_ONE_UP_ONCE)
        Stage::stageLayout->setTileCleared((u16)tile.x, (u16)tile.y);
    if (!releaseItem(hitSettings))
        return false;
    if (!hasSwitch()) {
        permanentDestroy = true;
        if (isByHands())
            releaseHands();
    } else if (isByHands()) {
        Stage::phantomHandsTargetEnabled = false;
    }
    if (!shown)
        switchState(&FlyingBlock::fadeInState, hitSettings);
    else if (hitSettings == HIT_UP)
        switchState(&FlyingBlock::hopState, hitSettings);
    else
        switchState(&FlyingBlock::usedState, hitSettings);
    return true;
}

bool FlyingBlock::fly()
{
    flyOn(*this, isByHands() ? 0 : getWave(*this), WAVE_SPEED);
    return true;
}

// The hands leave it behind.
bool FlyingBlock::fadeInState(s32 hitSettings)
{
    if (updateStep == 0) {
        collider.optionFlag = Collider::NO_BREAK_PARTICLES;
        fadesIn = true;
        alpha = 0;
        this->hitSettings = hitSettings;
        shown = true;
        letsThrough = 1;
        updateStep++;
    } else if (updateStep != -1) {
        if (fadesIn) {
            alpha++;
            alpha &= ALPHA_MAX;
            if (alpha == 0)
                fadesIn = false;
        }
        letsThrough = 2;                    // the same as 1
    }
    return true;
}

bool FlyingBlock::usedState(s32 hitSettings)
{
    if (updateStep == 0) {
        collider.optionFlag = Collider::NO_BREAK_PARTICLES;
        letsThrough = 1;
        updateStep++;
    } else if (updateStep != -1) {
        letsThrough = 2;
    }
    return true;
}

bool FlyingBlock::hopState(s32 hitSettings)
{
    if (hop(*this))
        switchState(&FlyingBlock::usedState, 1);
    return true;
}

bool FlyingBlock::flyingState(s32 hitSettings)
{
    if (updateStep == 0) {
        flyingModel.init(0, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        updateStep++;
    } else if (updateStep != -1) {
        updateTurnTimer(*this);
        fly();
        flyingModel.update();
    }
    return true;
}

bool FlyingBlock::updateState(s32 hitSettings)
{
    return (this->*updateFunction)(hitSettings);
}

static inline bool isSet(const FlyingBlock::StateFunction& function) { return *(const u32*)&function != 0; }

bool FlyingBlock::switchState(StateFunction function, s32 hitSettings)
{
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(hitSettings);
    }
    updateFunction = function;
    updateStep = 0;
    return (this->*updateFunction)(hitSettings);
}

bool FlyingBlock::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_FLYING_BLOCK_MODEL);
    if (!flyingModel.create(modelFile, FS::Cache::getFile(FILE_FLYING_BLOCK_ANIMATION), 0, 0, 0))
        return false;
    if (!hitModel.create(FS::Cache::getFile(FILE_HIT_BLOCK_MODEL), 0, 0))
        return false;
    return usedModel.create(FS::Cache::getFile(FILE_USED_BLOCK_MODEL), 0, 0);
}

bool FlyingBlock::loadResources()
{
    FS::Cache::loadFile(FILE_FLYING_BLOCK_MODEL, false);
    FS::Cache::loadFile(FILE_FLYING_BLOCK_ANIMATION, false);
    FS::Cache::loadFile(FILE_USED_BLOCK_MODEL, false);
    FS::Cache::loadFile(FILE_HIT_BLOCK_MODEL, false);
    return true;
}

Object* FlyingBlock::construct()
{
    return new FlyingBlock;
}

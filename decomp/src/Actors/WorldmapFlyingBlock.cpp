// ov054
#include "Actors/WorldmapFlyingBlock.hpp"
#include "Actors/FlyingBlockParts.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "System/Save.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum { FILE_HIT_BLOCK_MODEL = 0x52B, FILE_WINGS_ANIMATION = 0x5B5 };
enum { ANIMATION_AIR, ANIMATION_LIQUID };
enum { WAVE_SPEED = 0x200, WAVE_SPEED_LIQUID = 0x100 };

enum DroppedItem {                          // of StageEntity::droppedItems
    DROPPED_ONE_UP = 3,
    DROPPED_FLOWER,
    DROPPED_MINI_MUSHROOM,
    DROPPED_BLUE_SHELL,
    DROPPED_MEGA_MUSHROOM
};

#define FLIGHT_SPEED_LIQUID FX32(0.3125)
#define RANGE FX32(384)                     // from the player
#define LEFT_END FX32(-24)

const u8 WorldmapFlyingBlock::items[BLOCK_ITEM_COUNT] = {
    DROPPED_FLOWER, DROPPED_MINI_MUSHROOM, DROPPED_ONE_UP, DROPPED_BLUE_SHELL, DROPPED_MEGA_MUSHROOM
};
const CollisionMgr::PointSensor WorldmapFlyingBlock::bottomSensor(CollisionMgr::SENSOR_DONT_MOVE, 0, FX32(-16));
const CollisionMgr::PointSensor WorldmapFlyingBlock::topSensor(CollisionMgr::SENSOR_DONT_MOVE, 0, FX32(32));
const CollisionMgr::PointSensor WorldmapFlyingBlock::sideSensor(CollisionMgr::SENSOR_DONT_MOVE, FX32(24), FX32(8));
const CollisionMgr::PointSensor WorldmapFlyingBlock::wallSensor(CollisionMgr::SENSOR_DONT_MOVE, FX32(24), FX32(8));
const s32 WorldmapFlyingBlock::turnTimes[3] = { 0, 384, 409 };
// The mini mushrooms are at the end: chooseItem() leaves them out by looking at fewer.
const u8 WorldmapFlyingBlock::itemChances[2][CHANCES] = {
    {
        BLOCK_FLOWER, BLOCK_FLOWER, BLOCK_FLOWER, BLOCK_BLUE_SHELL, BLOCK_BLUE_SHELL, BLOCK_BLUE_SHELL, BLOCK_ONE_UP,
        BLOCK_MINI_MUSHROOM, BLOCK_MINI_MUSHROOM, BLOCK_MINI_MUSHROOM
    },
    {
        BLOCK_FLOWER, BLOCK_FLOWER, BLOCK_BLUE_SHELL, BLOCK_BLUE_SHELL, BLOCK_MEGA_MUSHROOM, BLOCK_MEGA_MUSHROOM,
        BLOCK_MEGA_MUSHROOM, BLOCK_MEGA_MUSHROOM, BLOCK_MINI_MUSHROOM, BLOCK_MINI_MUSHROOM
    }
};
enum { CHANCES_WITHOUT_MINI = 7, BETTER_CHANCES_WITHOUT_MINI = 8 };

const ActorProfile WorldmapFlyingBlock::profile = {
    WorldmapFlyingBlock::construct, 0x105, 0x105, WorldmapFlyingBlock::loadResources
};

bool WorldmapFlyingBlock::skipRender()
{
    return false;
}

s32 WorldmapFlyingBlock::onDestroy()
{
    collider.unlink();
    if (!broken && unk64C != 0) {
        Base* object = ProcessManager::getObjectByID(unk64C);
        if (object != NULL)
            object->destroy();
    }
    return 1;
}

void WorldmapFlyingBlock::onCleanupResources()
{
}

s32 WorldmapFlyingBlock::onRender()
{
    wrapPosition(position, &rotation, true);
    Vec3 place(position.x, position.y, position.z);
    Vec3s turned = rotation;
    Model* model;                           // it has no other states
    if (updateFunction == &WorldmapFlyingBlock::flyingState) {
        model = &flyingModel;
    } else if (updateFunction == &WorldmapFlyingBlock::hopState) {
        place.y += FX32(8);
        model = &hitModel;
    } else if (updateFunction == &WorldmapFlyingBlock::usedState) {
        place.y += FX32(8);
        model = &usedModel;
    }
    placeFlyingBlock(*model, place, turned);
#ifdef NSMB_PC
    PC_modelVariant = 1;                    // the red one
#endif
    model->render(&scale);
    return 1;
}

static inline bool isFar(const Vec3& position)
{
    const Vec3& player = Game::getPlayer(Game::localPlayerID)->position;
    fx32 distanceX = position.x - player.x;
    fx32 distanceY = position.y - player.y;
    return MATH_ABS(distanceX) >= RANGE || MATH_ABS(distanceY) >= RANGE;
}

bool WorldmapFlyingBlock::isFarStanding()
{
    return isFar(position);
}

bool WorldmapFlyingBlock::isFarTurning()
{
    return isFar(position);
}

// Only when it flies away from the player.
bool WorldmapFlyingBlock::isFarStraight()
{
    if (position.x < LEFT_END)
        return true;
    const Vec3& player = Game::getPlayer(Game::localPlayerID)->position;
    fx32 distanceX = position.x - player.x;
    fx32 distanceY = position.y - player.y;
    if (MATH_ABS(distanceY) >= RANGE)
        return true;
    if (MATH_ABS(distanceX) < RANGE)
        return false;
    if (flightSpeed < 0)
        return position.x < player.x;
    if (flightSpeed > 0)
        return position.x > player.x;
    return true;
}

bool WorldmapFlyingBlock::goesAway()
{
    if (Game::flags & Game::FLAG_ALL_OBJECTS)
        return false;
    if (surroundings.getActorGroundCollision() != CollisionMgr::NOTHING)
        return false;
    if (Stage::stageBlocks.header->settings & STAGE_WRAP_AROUND)
        return false;
    return (this->*goesAwayFunction)();
}

bool WorldmapFlyingBlock::updateMain()
{
    updateState(0);
    if (touchTimer <= 0) {
        if (collider.collisionResult & CollisionMgr::BLOCK_DESTROYED) {
            if (Stage::actorFreezeFlag & ACTOR_CATEGORY_ENTITIES)
                return true;
            breakFlyingBlock(*this);
            collider.unlink();
            broken = true;
            destroy(true);
            return true;
        }
        collider.updatePosition();
    } else {
        updateTouchTimer(*this);
    }
    if (goesAway())
        destroy(true);
    return true;
}

void WorldmapFlyingBlock::sideCallback(StageActor& self, StageActor& other)
{
    WorldmapFlyingBlock& block = static_cast<WorldmapFlyingBlock&>(self);
    if (block.touchTimer > 0)
        return;
    if (other.id == OBJECT_PLAYER) {
        Player& player = static_cast<Player&>(other);
        if (player.getShellState() == SHELL_SLIDING)
            block.hit(HIT_UP);
        else
            squeezePlayer(block, player);
    } else if (isShellActor(other) && other.linkedPlayerID >= 0) {
        block.hit(HIT_UP);
    }
}

void WorldmapFlyingBlock::topCallback(StageActor& self, StageActor& other)
{
    touchFlyingBlockTop(static_cast<WorldmapFlyingBlock&>(self), other);
}

void WorldmapFlyingBlock::bottomCallback(StageActor& self, StageActor& other)
{
    touchFlyingBlockBottom(static_cast<WorldmapFlyingBlock&>(self), other);
}

void WorldmapFlyingBlock::initCollider()
{
    initFlyingBlockCollider(*this);
}

s8 WorldmapFlyingBlock::chooseItem()
{
    u32 better = settings & SETTING_BETTER_ITEMS;
    s8 chosen = itemChances[better][Net::getRandomBelow(0x7FFF) % CHANCES];
    if (!Save::mainSave.miniMushroomUnlocked && chosen == BLOCK_MINI_MUSHROOM) {
        if (better == 0)
            chosen = itemChances[0][Net::getRandomBelow(0x7FFF) % CHANCES_WITHOUT_MINI];
        else if (better == 1)
            chosen = itemChances[1][Net::getRandomBelow(0x7FFF) % BETTER_CHANCES_WITHOUT_MINI];
    }
    item = chosen;
    return chosen;
}

s32 WorldmapFlyingBlock::onCreate()
{
    tile.x = position.x >> 12;
    tile.y = -(position.y >> 12);
    if (Stage::stageLayout->isTileCleared((u16)tile.x, (u16)tile.y))
        return 0;
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    wingsAnimation.setFrame(FX32(1));
    startFlight(*this);
    RangeFunction rangeFunctions[FLIGHT_COUNT] = {
        &WorldmapFlyingBlock::isFarStraight, &WorldmapFlyingBlock::isFarTurning, &WorldmapFlyingBlock::isFarStanding
    };
    goesAwayFunction = rangeFunctions[settings >> SETTING_FLIGHT_SHIFT & 0xF];
    chooseItem();
    wavePhase = 0;
    flightPosition.x = position.x;
    flightPosition.y = position.y;
    flightPosition.z = position.z;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    letsThrough = false;
    touchTimer = 0;
    initCollider();
    surroundings.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    unk606 = 0;
    unk64C = 0;
    initTurnTimer(*this);
    activeSize.x = 256;
    activeSize.y = 96;
    viewOffset.x = 0;
    viewOffset.y = 16;
    renderSize.x = 0;
    renderSize.y = 0;
    broken = false;
    letsThrough = false;
    touchTimer = -1;
    unk604 = 1;
    switchState(&WorldmapFlyingBlock::flyingState, 1);
    return 1;
}

s32 WorldmapFlyingBlock::findWayFromWall()
{
    static CollisionMgr wallCollision;
    CollisionMgr::PointSensor sensor = wallSensor;
    for (s32 i = 0; i < 2; i++) {
        wallCollision.init(this, NULL, NULL, &sensor, NULL);
        fx32 speed = FX32(-1);
        if (wallCollision.updateSideSensors(&speed, (CollisionMgr::SensorFlags)0))
            return RIGHT;
        speed = FX32(1);
        if (wallCollision.updateSideSensors(&speed, (CollisionMgr::SensorFlags)0))
            return LEFT;
        sensor.x -= FX32(16);
    }
    return -1;
}

bool WorldmapFlyingBlock::releaseItem(s32 hitSettings)
{
    if (updateFunction != &WorldmapFlyingBlock::flyingState)
        return false;
    // The other way when something is there.
    if (hitSettings == HIT_UP) {
        if (surroundings.updateTopSensor(CollisionMgr::NOTHING))
            hitSettings = HIT_DOWN;
    } else if (hitSettings == HIT_DOWN) {
        if (surroundings.updateBottomSensor(false))
            hitSettings = HIT_UP;
    }

    Vec3 place;
    if (hitSettings == HIT_UP) {
        place.x = position.x;
        place.y = position.y + FX32(3);
        place.z = position.z;
    } else {
        place = position;
    }
    s32 way = findWayFromWall();
    flightSpeed = velocity.x;
    u8 dropped = items[item];
    if (way < 0) {
        if (dropped == DROPPED_MINI_MUSHROOM) {
            place.y -= FX32(2);
        } else if (dropped == DROPPED_MEGA_MUSHROOM) {
            place.y -= FX32(3);
            place.z -= FX32(4);
        }
        dropItem(place, dropped, playerID, hitSettings, false, true);
    } else {
        u32 behavior = Item::SPAWN_THROWN_UP << Item::SETTING_BEHAVIOR_SHIFT;
        if (hitSettings == HIT_DOWN)
            behavior = Item::SPAWN_THROWN_DOWN << Item::SETTING_BEHAVIOR_SHIFT;
        dropItem(place, dropped, playerID, behavior, (u8)way);
    }
    Save::disableCurrentWorldmapActor(MainSave::WorldmapActor::FLYING_BLOCK);
    return true;
}

bool WorldmapFlyingBlock::hit(s32 hitSettings)
{
    if (item == BLOCK_ONE_UP)
        Stage::stageLayout->setTileCleared((u16)tile.x, (u16)tile.y);
    if (!releaseItem(hitSettings))
        return false;
    permanentDestroy = true;
    if (hitSettings == HIT_UP)
        switchState(&WorldmapFlyingBlock::hopState, hitSettings);
    else
        switchState(&WorldmapFlyingBlock::usedState, hitSettings);
    return true;
}

bool WorldmapFlyingBlock::fly()
{
    flyOn(*this, getWave(*this), waveSpeed);
    return true;
}

bool WorldmapFlyingBlock::usedState(s32 hitSettings)
{
    if (updateStep == 0) {
        collider.optionFlag = Collider::NO_BREAK_PARTICLES;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        letsThrough = true;
        updateStep++;
    }
    return true;
}

bool WorldmapFlyingBlock::hopState(s32 hitSettings)
{
    if (hop(*this))
        switchState(&WorldmapFlyingBlock::usedState, 1);
    return true;
}

inline void WorldmapFlyingBlock::changeSpeed(fx32 speed)
{
    if (velocity.x > 0)
        velocity.x = speed;
    else if (velocity.x < 0)
        velocity.x = -speed;
}

bool WorldmapFlyingBlock::flyingState(s32 hitSettings)
{
    if (updateStep == 0) {
        waveSpeed = WAVE_SPEED;
        flyingModel.init(ANIMATION_AIR, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        inLiquid = false;
        updateStep++;
    } else if (updateStep != -1) {
        s8 liquid = CollisionMgr::getLiquidCollision(flightPosition.x, flightPosition.y, NULL, -1);
        if (liquid != inLiquid) {
            if (liquid) {
                waveSpeed = WAVE_SPEED_LIQUID;
                changeSpeed(FLIGHT_SPEED_LIQUID);
                flyingModel.init(ANIMATION_LIQUID, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
            } else {
                waveSpeed = WAVE_SPEED;
                changeSpeed(FLIGHT_SPEED);
                flyingModel.init(ANIMATION_AIR, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
            }
            inLiquid = liquid;
        }
        updateTurnTimer(*this);
        fly();
        flyingModel.update();
    }
    return true;
}

bool WorldmapFlyingBlock::updateState(s32 hitSettings)
{
    return (this->*updateFunction)(hitSettings);
}

static inline bool isSet(const WorldmapFlyingBlock::StateFunction& function) { return *(const u32*)&function != 0; }

bool WorldmapFlyingBlock::switchState(StateFunction function, s32 hitSettings)
{
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(hitSettings);
    }
    updateFunction = function;
    updateStep = 0;
    return (this->*updateFunction)(hitSettings);
}

bool WorldmapFlyingBlock::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_FLYING_BLOCK_MODEL);
    if (!flyingModel.create(modelFile, FS::Cache::getFile(FILE_FLYING_BLOCK_ANIMATION), 0, 0, 0))
        return false;
    void* wingsFile = FS::Cache::getFile(FILE_WINGS_ANIMATION);
    if (!wingsAnimation.create(&flyingModel.renderObj, wingsFile, 0, flyingModel.texture))
        return false;
    if (!hitModel.create(FS::Cache::getFile(FILE_HIT_BLOCK_MODEL), 0, 0))
        return false;
    return usedModel.create(FS::Cache::getFile(FILE_USED_BLOCK_MODEL), 0, 0);
}

bool WorldmapFlyingBlock::loadResources()
{
    FS::Cache::loadFile(FILE_FLYING_BLOCK_MODEL, false);
    FS::Cache::loadFile(FILE_FLYING_BLOCK_ANIMATION, false);
    FS::Cache::loadFile(FILE_USED_BLOCK_MODEL, false);
    FS::Cache::loadFile(FILE_HIT_BLOCK_MODEL, false);
    FS::Cache::loadFile(FILE_WINGS_ANIMATION, false);
    return true;
}

Object* WorldmapFlyingBlock::construct()
{
    return new WorldmapFlyingBlock;
}

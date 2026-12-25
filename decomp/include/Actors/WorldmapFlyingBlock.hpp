#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Graphics/Model.hpp"
#include "Physics/Collider.hpp"

// The flying block that walks about on the world map, in a stage: with an item by chance. When it was hit it is gone
// from the map. Object 0x105.
class WorldmapFlyingBlock : public StageEntity {
public:
    typedef bool (WorldmapFlyingBlock::*StateFunction)(s32 hitSettings);
    typedef bool (WorldmapFlyingBlock::*RangeFunction)();

    enum Setting {
        SETTING_BETTER_ITEMS = 1,
        SETTING_RIGHT_SHIFT = 8,
        SETTING_FLIGHT_SHIFT = 12,          // Flight
        SETTING_TURN_TIME_SHIFT = 20        // index of turnTimes
    };

    enum Flight {
        FLIGHT_STRAIGHT,
        FLIGHT_TURNS,                       // each time when it is in the middle on its way down
        FLIGHT_STANDS,
        FLIGHT_COUNT
    };

    enum BlockItem {
        BLOCK_FLOWER,
        BLOCK_MINI_MUSHROOM,                // rarer until one was found in a stage
        BLOCK_ONE_UP,                       // it doesn't come back
        BLOCK_BLUE_SHELL,
        BLOCK_MEGA_MUSHROOM,
        BLOCK_ITEM_COUNT
    };
    enum { CHANCES = 10 };

    ModelAnm flyingModel;
    Model hitModel;                         // with its wings, while it hops
    Model usedModel;
    Animation wingsAnimation;               // of the texture
    Animation unk5DC;
    RangeFunction goesAwayFunction;
    s8 unk604;
    s8 letsThrough;                         // not 0: a player who is squeezed goes through it; else it turns back
    s8 unk606;
    StateFunction unk608;                   // never used
    StateFunction updateFunction;
    s8 updateStep;                          // -1: the state ends
    fx32 flightSpeed;
    Vec3 flightPosition;                    // without the waves
    Vec2 tile;                              // where it began: in pixels, y downwards; not fixed point
    s32 wavePhase;
    s32 waveSpeed;
    s8 item;                                // BlockItem
    s8 unk645;
    s8 playerID;                            // who hit it
    s8 touchTimer;                          // frames in which nothing touches it
    s8 broken;
    s8 inLiquid;
    u32 unk64C;                             // of an object that goes away with it; never set
    s32 turnTimer;
    CollisionMgr surroundings;
    Collider collider;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~WorldmapFlyingBlock() {}
    virtual bool updateMain();
    virtual bool skipRender();

    bool isFarStraight();
    bool isFarTurning();
    bool isFarStanding();
    bool goesAway();

    void initCollider();
    s8 chooseItem();
    s32 findWayFromWall();                  // a direction, or -1 when no wall is near
    bool releaseItem(s32 hitSettings);
    bool hit(s32 hitSettings);              // FlyingBlockHit, as for the states
    bool fly();
    void changeSpeed(fx32 speed);           // in the direction it has

    bool updateState(s32 hitSettings);
    bool switchState(StateFunction function, s32 hitSettings);
    bool flyingState(s32 hitSettings);
    bool hopState(s32 hitSettings);
    bool usedState(s32 hitSettings);

    static void sideCallback(StageActor& self, StageActor& other);
    static void topCallback(StageActor& self, StageActor& other);
    static void bottomCallback(StageActor& self, StageActor& other);
    static bool loadResources();
    static Object* construct();

    static const u8 items[BLOCK_ITEM_COUNT];            // of StageEntity::droppedItems
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor topSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const CollisionMgr::PointSensor wallSensor;  // the second time a tile closer
    static const s32 turnTimes[3];
    static const u8 itemChances[2][CHANCES];            // BlockItem
    static const ActorProfile profile;
};
CHECK_SIZEOF(WorldmapFlyingBlock, 0x778);

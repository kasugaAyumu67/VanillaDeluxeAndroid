#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Graphics/Animation.hpp"
#include "Physics/Collider.hpp"

// A block with wings that lets something out when it is hit: an item or a switch. The phantom hands may bring it.
// Object 0x104.
class FlyingBlock : public StageEntity {
public:
    typedef bool (FlyingBlock::*StateFunction)(s32 hitSettings);

    enum Setting {
        SETTING_ITEM = 7,
        SETTING_RIGHT_SHIFT = 8,
        SETTING_FLIGHT_SHIFT = 12,          // Flight
        SETTING_HANDS_SHIFT = 16,           // the phantom hands' bit in Stage::phantomHandsDisableMask
        SETTING_TURN_TIME_SHIFT = 20,       // index of turnTimes
        SETTING_SWITCH_SHIFT = 24,          // for the switch
        SETTING_BY_HANDS_SHIFT = 28
    };

    enum Flight {
        FLIGHT_STRAIGHT,
        FLIGHT_TURNS,                       // each time when it is in the middle on its way down
        FLIGHT_STANDS
    };

    enum BlockItem {                        // the first ones as StageEntity::droppedItems has them
        ITEM_ONE_UP_ONCE = 3,               // it doesn't come back
        ITEM_FIRST_SWITCH = 4,
        SWITCH_COUNT = 3
    };

    ModelAnm flyingModel;
    Model hitModel;                         // without the wings, while it hops
    Model usedModel;
    s8 shown;                               // the phantom hands draw it themselves
    StateFunction updateFunction;
    s8 updateStep;                          // -1: the state ends
    s8 touchTimer;                          // frames in which nothing touches it
    Vec3 flightPosition;                    // without the waves
    Vec2 tile;                              // where it began: in pixels, y downwards; not fixed point
    s32 wavePhase;
    fx32 flightSpeed;
    s8 item;                                // BlockItem
    s8 unk5F1;
    s8 playerID;                            // who hit it
    s8 broken;
    s8 letsThrough;                         // not 0: a player who is squeezed goes through it; else it turns back
    s8 fadesIn;
    s32 alpha;
    s32 hitSettings;                        // for the item; nothing reads it
    u32 switchGUID;                         // goes away with it
    s32 turnTimer;
    CollisionMgr surroundings;
    Collider collider;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~FlyingBlock() {}
    virtual bool updateMain();
    virtual bool playerCollision(ActiveCollider& self, ActiveCollider& other);
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool isByHands() const { return (settings >> SETTING_BY_HANDS_SHIFT & 0xF) != 0; }
    bool hasSwitch() const { return item >= ITEM_FIRST_SWITCH; }
    void releaseHands();
    void updateHandsTarget();
    u32 updateSurroundings();
    void initCollider();
    bool releaseItem(s32 hitSettings);
    bool hit(s32 hitSettings);              // FlyingBlockHit, as for the states
    bool fly();

    bool updateState(s32 hitSettings);
    bool switchState(StateFunction function, s32 hitSettings);
    bool flyingState(s32 hitSettings);
    bool hopState(s32 hitSettings);
    bool usedState(s32 hitSettings);
    bool fadeInState(s32 hitSettings);

    static void sideCallback(StageActor& self, StageActor& other);
    static void topCallback(StageActor& self, StageActor& other);
    static void bottomCallback(StageActor& self, StageActor& other);
    static bool loadResources();
    static Object* construct();

    static const u16 switchObjectIDs[SWITCH_COUNT];     // of Stage::objectIDTable
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor topSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const s32 turnTimes[3];
    static const ActorProfile profile;
};
CHECK_SIZEOF(FlyingBlock, 0x72C);

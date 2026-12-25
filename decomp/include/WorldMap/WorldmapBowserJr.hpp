#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Graphics/Animation.hpp"
#include "WorldMap/WorldMap.hpp"

// Bowser Jr. on the world map: he walks a route with the camera behind him, into a tower or castle or out of one.
class WorldmapBowserJr : public Actor {
public:
    enum { OBJECT_ID = 320 };
    enum Setting {
        ROUTE_MASK = 0xF,               // in WorldMap::routes
        SETTING_PEACH = 0x10000000      // he has Peach with him
    };
    enum State { STATE_WAIT, STATE_WALK, STATE_STAND, STATE_LEAVE, STATE_COUNT };
    typedef void (WorldmapBowserJr::*StateFunction)();

    ModelAnm model;
    ModelAnm way;                       // its joint goes the way from one node to the next
    const WorldmapStep* step;
    Vec3 place;                         // where the joint is
    StateFunction update;
    u32 state;                          // State
    BOOL stateChanged;
    s32 timer;
    BOOL backwards;                     // this step, from the way's end to its beginning
    BOOL shown;
    u32 route;
    u32 dustEmitter;
    fx32 cameraDistance;                // that the camera still has to go back
    fx32 lastY;
    bool jumps;                         // up or down between two heights: no dust
    bool withPeach;

    WorldmapBowserJr() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~WorldmapBowserJr();

    void updateState();
    void setState(u32 state);

    static Object* construct();
    static const ActorProfile profile;
    static bool loadFiles();

private:
    struct Files { u32 model, animation; };

    void updateLeave();
    void beginLeave();
    void updateStand();
    void beginStand();
    void updateWalk();
    void beginWalk();
    void updateWait();
    void beginWait();

    void startStep();

    static StateFunction beginFunctions[STATE_COUNT];
    static StateFunction updateFunctions[STATE_COUNT];
    static const Files files[2];        // by withPeach
};
CHECK_SIZEOF(WorldmapBowserJr, 0x2B4);

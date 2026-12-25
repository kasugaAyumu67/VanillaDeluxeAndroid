#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Graphics/Model.hpp"

// The eight worlds in a ring, one to choose: object 0x13D of WorldSelectScene.
class WorldSelectRing : public Actor {
public:
    typedef void (WorldSelectRing::*StateFunction)();

    enum { WORLD_COUNT = 8 };
    enum State { STATE_CHOOSE, STATE_TURN, STATE_COUNT };

    Model models[WORLD_COUNT];
    StateFunction update;
    u32 state;                      // State
    u32 stateChanged;
    s32 turnTimer;
    fx32 radius;
    s16 angle;
    bool turnsBack;
    u8 selected;                    // the world

    WorldSelectRing() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~WorldSelectRing();

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;

private:
    void updateState();
    void setState(u32 newState);

    void updateTurn();
    void beginTurn();
    void updateChoose();
    void beginChoose();

    static const u32 modelFileIDs[WORLD_COUNT];
    static StateFunction beginFunctions[STATE_COUNT];
    static StateFunction updateFunctions[STATE_COUNT];
};
CHECK_SIZEOF(WorldSelectRing, 0x5BC);

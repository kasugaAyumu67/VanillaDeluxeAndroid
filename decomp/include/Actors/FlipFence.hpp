#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/LargeFlipFenceRenderer.hpp"
#include "Graphics/Model.hpp"

// A part of a fence that turns around when a player on it hits it, and takes everyone who climbs on it to the other
// side. Object 0x2F; the large one is 0x30.
class FlipFence : public StageEntity {
public:
    typedef bool (FlipFence::*StateFunction)();

    enum { MAX_ENTITIES = 16 };

    enum TurnDirection {
        TURNS_RIGHT,                        // its near side
        TURNS_LEFT
    };

    LargeFlipFenceRenderer largePanel;
    Model panel;                            // of the small one
    Model frame;
    const StateFunction* updateFunction;
    u32 touchingGUIDs[MAX_ENTITIES];        // the enemies on it, in this frame
    u32 turningGUIDs[MAX_ENTITIES];         // those that turn with it
    Vec3 framePosition;
    Vec3 center;
    fx32 playerX[2];                        // where they were when it began to turn, from the center
    fx32 playerY[2];
    fx32 playerZ[2];
    fx32 entityX[MAX_ENTITIES];
    fx32 entityY[MAX_ENTITIES];
    fx32 entityZ[MAX_ENTITIES];
    s16 entityRotationY[MAX_ENTITIES];
    u32 unk6E8;
    u32 isLarge;
    s32 turned;                             // so far
    s16 angle;                              // so far, with the direction
    u16 touchingCount;
    u16 turnDirection;                      // TurnDirection
    u16 turning;                            // bool
    u8 playerTurns[2];                      // bool: with it
    s8 playerTouches[2];                    // its ID, in this frame; -1: it doesn't
    s8 updateStep;                          // -1: the state ends

    FlipFence() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual bool preUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~FlipFence() {}

    bool turnState();
    void endPlayerTurns();
    void updatePlayers();
    void endEntityTurns(s16 angle);
    void updateEntities(s16 angle);
    void updateEntity(s16 angle, s32 index);
    bool waitState();
    // How large something x from the center looks: what comes nearer grows.
    fx32 getPerspectiveScale(fx32 x, s16 angle);
    void beginTurn();
    void holdPlayer(s32 playerID);
    bool updateState();
    bool switchState(const StateFunction& function);

    static bool loadResources();
    static void activeCallback(ActiveCollider& self, ActiveCollider& other);
    static Object* construct();

    static const s16 largeSpeeds[2];        // by TurnDirection
    static const s16 smallSpeeds[2];
    static const fx32 entityDepths[2];      // from the fence; the second one is for Amps
    static const AcConfig smallCollider;
    static const AcConfig largeCollider;
    static const ActorProfile profile;

    static const StateFunction sWaitState;
    static const StateFunction sTurnState;

private:
    void updatePlayer(s32 playerID);
    void addTurn(s16 speed);
    bool hasTurned() const;
    static Vec3 getPicturePosition(const Vec3& position, s32 playerID);
};
CHECK_SIZEOF(FlipFence, 0x704);

class LargeFlipFence : public FlipFence {
public:
    virtual ~LargeFlipFence() {}

    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(LargeFlipFence, 0x704);

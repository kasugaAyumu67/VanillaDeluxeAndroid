#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"
#include "Math/ArcFunction.hpp"

// One of a stage's three big coins. When it was found in an earlier run it is only a shadow of itself. Object 0x43.
class StarCoin : public StageEntity3D {
public:
    typedef bool (StarCoin::*StateFunction)();

    enum Setting {
        SETTING_HALF_TILE_DOWN = 0xF,
        SETTING_HALF_TILE_RIGHT = 0xF0,
        SETTING_COIN_SHIFT = 8,
        SETTING_FENCE_LAYER_SHIFT = 12,
        SETTING_OTHER_BOX = 0xF0000,
        SETTING_EVENT_STAYS_SHIFT = 20      // else the event it turns on ends after a time
    };

    enum CollectedStep {
        JUMPS_UP,
        STAYS,
        FLIES_AWAY
    };

    ArcFunction arc;                        // not used, as the next one
    const StateFunction* updateFunction;
    Vec3 unk4D0;
    Vec3 startPosition;
    Vec3 filePosition;                      // what ObjectMemory knows it by
    u32 unk500;
    u32 eventStays;
    u32 wasCollected;                       // in an earlier run
    u32 coinID;
    u32 fenceLayer;                         // index of StageEntity::layerFlag; 2: in front
    u16 timer;
    u16 eventID;                            // turned on when somebody takes it
    u16 isNew;                              // it was taken now; StageHUD doesn't know yet
    u16 collectedStep;                      // CollectedStep
    bool fliesUp;                           // the stage is on the other screen
    u8 eventTime;                           // for setTimedEvent()
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual bool onPrepareResources();
    virtual ~StarCoin() {}
    virtual bool updateMain();
    virtual void onBlockHit();
    virtual void onEntityHit();             // a shell takes it for the player

    bool updateCollected();                 // true when somebody took it
    void collect();
    bool isOutOfViewY(const Vec3& position, const FxRect& boundingBox, s8 playerID) const;

    bool updateState();
    bool switchState(const StateFunction& function);
    bool waitState();
    bool collectedState();

    static bool loadResources();
    static Object* construct();

    static const StateFunction waitFunction;
    static const StateFunction collectedFunction;
    static const u8 coinBits[3];            // for StageHUD::newStarCoins
    static const AcConfig acConfig;
    static const AcConfig otherAcConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(StarCoin, 0x520);

#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"
#include "Physics/Collider.hpp"

// One of the eight red coins of a ring: only there while the ring's event is on. The last one gives an item. Object 0x50.
class RedCoin : public StageEntity3D {
public:
    typedef bool (RedCoin::*StateFunction)();

    enum { COIN_COUNT = 8 };
    enum { SETTING_RING = 0xF };            // index of Stage::redCoinCounts

    enum NumberStep {
        NUMBER_FLIES,
        NUMBER_STAYS,
        NUMBER_BEATS                        // the last one
    };

    const StateFunction* updateFunction;
    Collider collider;
    Vec2 numberScale;
    u32 ringID;
    u32 allSettings;
    u16 numberStep;                         // NumberStep
    u16 numberTimer;
    u16 shown;
    u16 number;                             // how many were taken with this one; 0 before
    u16 paletteTimer;
    u16 paletteFrame;
    u16 palette;
    bool shrinks;
    u8 beats;
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~RedCoin() {}
    virtual bool updateMain();

    bool updateCollected();                 // true when somebody took it
    void dropReward();                      // an item from above, by the player's powerup

    bool updateState();
    bool switchState(const StateFunction& function);
    bool hiddenState();
    bool shownState();
    bool collectedState();

    static Object* construct();

    static const StateFunction hiddenFunction;
    static const StateFunction collectedFunction;
    static const StateFunction shownFunction;
    static const u16 palettes[4];           // of the last coin's number
    static const u32 rewardSettings[3];     // Item's
    static const ColliderInfo colliderInfo;
    static const ActorProfile profile;
};
CHECK_SIZEOF(RedCoin, 0x538);

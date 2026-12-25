#pragma once

#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Graphics/Model.hpp"

// The red ring: who goes through it lets the red coins appear for a while. Object 0x97.
class RedCoinRing : public StageEntity {
public:
    typedef bool (RedCoinRing::*StateFunction)();

    enum Setting {
        SETTING_HALF_TILE_RIGHT = 0x10,
        SETTING_EVENT_OFF_SHIFT = 12,       // with the next one: its event goes off instead of on
        SETTING_SWITCHES_SHIFT = 16,        // StageLayout::Switch, turned on too
        SETTING_FOREVER_SHIFT = 20          // else for RED_COIN_TIME
    };

    Model model;
    Animation animation;                    // of the texture
    StateFunction updateFunction;
    StateFunction lastFunction;             // nothing reads it
    Vec2 distances[Game::PLAYER_MAX];       // from its middle to the players'
    Vec2 lastDistances[Game::PLAYER_MAX];
    u32 unk4E4;
    s16 spinSpeed;                          // after it was used
    s8 spinTimer;                           // until it gets slower
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~RedCoinRing() {}
    virtual bool updateMain();

    void updateDistance(u32 playerID);
    bool checkCollided(u32 playerID);
    void saveDistance(u32 playerID) { lastDistances[playerID] = distances[playerID]; }
    void collect(u32 playerID);
    void easeRotation(s16& speed, s16 target, s16 step);

    bool updateState();
    bool switchState(StateFunction function);
    bool waitCollectState();
    bool collectedState();

    static bool loadResources();
    static Object* construct();

    static const StateFunction waitCollectFunction;
    static const StateFunction collectedFunction;
    static const ActorProfile profile;
};
CHECK_SIZEOF(RedCoinRing, 0x4EC);

inline bool isSet(const RedCoinRing::StateFunction& function) { return *(const u32*)&function != 0; }

#define RED_COIN_TIME 540                   // frames in which the coins are there

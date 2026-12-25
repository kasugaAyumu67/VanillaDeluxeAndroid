#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// A whirlpool that pulls the players down: object 0xE2. It comes and goes; Cheep Cheeps flee from it.
class Whirlpool : public StageEntity {
public:
    typedef bool (Whirlpool::*StateFunction)(void* arg);

    enum Setting { SETTING_VANISHES = 1 };  // else it stays there, small and harmless

    ModelAnm model;
    AnimationCtrl textureAnimation;
    StateFunction updateFunction;
    StateFunction lastUpdateFunction;
    u32 unk4D8;
    s16 timer;
    u32 unk4E0;
    s8 updateStep;                          // -1: the state ends
    u8 vanishes;                            // bool

    Whirlpool();
    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Whirlpool();
    virtual bool updateMain();

    bool growState(void* arg);
    bool restState(void* arg);
    bool spinState(void* arg);
    void playSpinSFX() const;
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static void activeCallback(ActiveCollider& self, ActiveCollider& other);        // pulls a player

    static bool loadResources();
    static Object* construct();

    static const FxRect visibleBox;
    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(Whirlpool, 0x4E8);

inline bool isSet(const Whirlpool::StateFunction& function) { return *(const u32*)&function != 0; }

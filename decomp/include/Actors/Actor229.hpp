#pragma once

#include "Entity/Process.hpp"
#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"

// Unfinished: object 0xE5. While its event is on, it sets one of three bits that nothing reads. It counts up to a level when
// that begins and down again when it ends, but shows nothing.
class Actor229 : public StageEntity {
public:
    typedef void (Actor229::*StateFunction)();

    enum StateID {
        STATE_OFF,
        STATE_RISING,
        STATE_ON,
        STATE_FALLING,
        STATE_COUNT
    };

    enum Setting {                          // the first bit of each
        SETTING_NUMBER_SHIFT = 20,
        SETTING_UNK24_SHIFT = 24,
        SETTING_DIRECTION_SHIFT = 28
    };

    StateFunction updateFunction;
    s32 stateID;                            // StateID
    BOOL stateBegins;
    s32 level;
    s32 levelTimer;                         // until the next one
    u8 unk40C;                              // 1 to 4
    u8 flag;                                // its bit

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~Actor229() {}
    virtual bool updateMain();

    void updateState();
    void switchState(s32 stateID);
    void fallState();
    void beginFall();
    void onState();
    void beginOn();
    void riseState();
    void beginRise();
    void offState();
    void beginOff();

    static bool loadResources();
    static Object* construct();

    static const StateFunction beginFunctions[STATE_COUNT];
    static const StateFunction updateFunctions[STATE_COUNT];
    static const ActorProfile profile;

private:
    bool isEventOn() const { return (Stage::events & eventMask) != 0; }
};
CHECK_SIZEOF(Actor229, 0x410);

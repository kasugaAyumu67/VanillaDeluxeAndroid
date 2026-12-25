#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Physics/Platform.hpp"

// A lift that rides wildly through its shaft once a player steps on it, object 0xD7. A script says what it does.
class SavageLift : public StageEntity {
public:
    typedef bool (SavageLift::*StateFunction)(s32 arg);

    enum State {
        STATE_STAY,
        STATE_WAIT_FOR_PLAYER,
        STATE_MOVE,
        STATE_SWING,
        STATE_BRAKE,
        STATE_DIP,
        STATE_PAUSE,
        STATE_COUNT
    };

    enum { SCRIPT_LENGTH = 14 };

    // What moveState takes: MOVE_DOWN | speed (FX32(1/16) a frame) << 16 | distance (tiles).
    enum MoveArg {
        MOVE_DISTANCE = 0xFF,
        MOVE_SPEED_SHIFT = 16,
        MOVE_DOWN = 0x10000000,
        MOVE_DOWN_MASK = 0xF0000000
    };

    // And swingState, with how often it gets level or to an end.
    enum SwingArg {
        SWING_COUNT = 0xFF,
        SWING_LEFT_FIRST = 0x100,
        SWING_BACK_WHEN_LEVEL = 0x10000     // to only one side
    };

    enum Sound {
        SFX_START = 0x5F,
        SFX_SWING = 0xAA,
        SFX_FALL = 0xAB,
        SFX_RISE = 0xAC
    };

    struct Step {
        u8 state;                           // State
        s32 arg;
    };

    Model model;
    RotatingPlatform platform;
    StateFunction updateFunction;
    s16 updateStep;                         // -1: the state ends
    s16 scriptStep;
    fx32 startY;                            // of the state
    fx32 acceleration;
    u8 swingsLeft;
    s16 timer;
    u32 unk50C;
    s32 turnSpeed;
    fx32 bobHeight;
    fx32 bobDecay;                          // so much less in each frame
    s32 bobPhase;
    s32 bobPhaseSpeed;
    u32 unk524;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~SavageLift() {}
    virtual bool updateMain();

    static bool loadResources();
    static Object* construct();

    void clearPlatformFlags(u32 flags);
    void setPlatformFlags(u32 flags);
    void setPlatformAngle(s16 angle);
    void initPlatform();
    bool isPlayerOnIt();

    void updateState();
    void switchState(StateFunction function, s32 arg);
    void nextStep();
    bool stayState(s32 arg);
    bool waitForPlayerState(s32 arg);
    bool moveState(s32 arg);
    bool swingState(s32 arg);
    bool brakeState(s32 arg);
    bool dipState(s32 arg);
    bool pauseState(s32 arg);

    static const Step script[SCRIPT_LENGTH];
    static const ActorProfile profile;

private:
    void bob();
    bool accelerate();
};
CHECK_SIZEOF(SavageLift, 0x528);

inline bool isSet(const SavageLift::StateFunction& function) { return *(const u32*)&function != 0; }

#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"

// Players press it down by standing on it: that pumps air into its BellowsPipe. Object 0xCB.
class Bellows : public StageEntity {
public:
    typedef bool (Bellows::*StateFunction)(void* arg);

    enum ObjectID { BELLOWS_ID = 0xCB };

    enum Load {                             // what is on it
        LOAD_NONE,
        LOAD_PLAYER,
        LOAD_GROUND_POUND
    };

    enum PumpFlag {
        PUMPED = 1,
        PUMPED_HARD = 2                     // with a ground pound
    };

    Model model;
    Collider collider;
    fx32 heightScale;                       // of its middle
    fx32 heightScaleInv;
    StateFunction updateFunction;
    u32 pumpFlags;                          // PumpFlag, until its pipe has seen them
    s8 updateStep;
    u8 load;                                // Load
    u8 pressSlowness;                       // a shift

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Bellows() {}
    virtual bool updateMain();

    void setModelCallback(NNSG3dSbcCallBackFunc function);
    void setModelOwner(void* owner);
    bool riseState(void* arg);
    bool pressedState(void* arg);
    bool waitState(void* arg);
    bool startState(void* arg);
    void setHeight(fx32 height);
    void updateHeightScale(fx32 height);
    Load updateLoad();
    bool updateState();
    bool switchState(StateFunction function, void* arg);

    static void modelCallback(NNSG3dRS* rs);
    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(Bellows, 0x508);

inline bool isSet(const Bellows::StateFunction& function) { return *(const u32*)&function != 0; }

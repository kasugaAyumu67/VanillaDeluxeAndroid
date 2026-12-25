#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// A spiked iron ball on a chain that turns around in a circle: object 0x82.
class BallAndChain : public StageEntity {
public:
    typedef bool (BallAndChain::*StateFunction)(void* arg);

    enum Setting {
        SETTING_START_ANGLE = 3,
        SETTING_CLOCKWISE = 0x10,
        SETTING_CLOCKWISE_SHIFT = 4
    };

    enum { PLACE_COUNT = 2 };

    ModelAnm model;
    StateFunction updateFunction;
    StateFunction lastFunction;             // not used
    Vec3 places[PLACE_COUNT];               // of the ball, and on the chain
    u32 unk4CC[2];
    s16 turnSpeed;
    s8 updateStep;                          // -1: the state ends

    BallAndChain();
    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~BallAndChain();
    virtual bool updateMain();

    void updatePlaces();
    bool turnState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();

    static const s16 turnSpeeds[2];
    static const fx32 placeDistances[PLACE_COUNT];          // from the middle of the circle
    static const s16 startAngles[4];
    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(BallAndChain, 0x4D8);

inline bool isSet(const BallAndChain::StateFunction& function) { return *(const u32*)&function != 0; }

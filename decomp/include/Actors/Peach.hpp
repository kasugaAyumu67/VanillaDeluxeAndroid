#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// Peach behind a boss's room, object 0x73, and the sign there in worlds 2 and 5, which turns around for Mini Mario.
class Peach : public StageEntity {
public:
    typedef bool (Peach::*StateFunction)(s32 arg);

    enum ObjectID { PEACH_ID = 0x73 };

    enum Setting {
        SETTING_CARRIED_OFF = 1             // by Bowser Jr.; else she is behind the last boss
    };

    enum ModelAnimation {
        ANIMATION_LOOKS_BACK,
        ANIMATION_LOOKS_BACK_SURPRISED,
        ANIMATION_WAIT,
        ANIMATION_SURPRISE,
        ANIMATION_CARRIED,
        ANIMATION_BATTLE_WAIT,
        ANIMATION_FALL_START,
        ANIMATION_FALL,
        ANIMATION_FALL_END,
        ANIMATION_KISS_WAIT,
        ANIMATION_KISS,
        ANIMATION_KISS_SMALL                // she bends down to small Mario
    };

    enum RescuePhase {                      // phase in rescuedState()
        RESCUE_IN_CAGE = 0,
        RESCUE_LOOKS_BACK = 1,
        RESCUE_IS_FREE = 2,
        RESCUE_JUMPS = 3,
        RESCUE_FLOATS_DOWN = 4,
        RESCUE_LANDS = 5,
        RESCUE_STANDS = 6,
        RESCUE_TURNS = 10,
        RESCUE_FACES_PLAYER = 11,
        RESCUE_THANKS = 20,
        RESCUE_PICTURE_CLOSES = 21,
        RESCUE_KISSES = 22,
        RESCUE_AFTER_KISS = 25,
        RESCUE_PICTURE_GOES = 26,
        RESCUE_DONE = 27,
        RESCUE_SURPRISED = 40,
        RESCUE_LOOKS_ASIDE = 42,
        RESCUE_WATCHES_PLAYER = 44
    };

    enum CarriedPhase {                     // and in carriedOffState()
        CARRIED_WAITS,
        CARRIED_SURPRISED,
        CARRIED_LIFTED,
        CARRIED_AWAY
    };

    ModelAnm peachModel;
    Model signModel;
    Vec3 signPosition;
    Vec3s signRotation;
    u32 fallEmitterIDs[3];                  // the last one isn't used
    u32 unk554;
    StateFunction updateFunction;
    s16 updateStep;                         // -1: the state ends
    s16 phase;
    s16 timer;
    s16 kissFrame;
    u8 told;                                // by the switch or the key: the scene goes on
    u8 isPeachVisible;

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Peach() {}
    virtual bool updateMain();

    bool updateState(s32 arg);
    bool switchState(StateFunction function, s32 arg);
    bool signState(s32 arg);                // Bowser Jr.'s scene was seen before: only the sign is there
    bool rescuedState(s32 arg);
    bool carriedOffState(s32 arg);

    static bool loadResources();
    static Object* construct();

    static const CollisionMgr::PointSensor bottomSensor;
    static const ActorProfile profile;

private:
    static bool hasSign();
    void updateSign();
};
CHECK_SIZEOF(Peach, 0x56C);

inline bool isSet(const Peach::StateFunction& function) { return *(const u32*)&function != 0; }

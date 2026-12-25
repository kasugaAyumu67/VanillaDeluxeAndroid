#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Physics/Platform.hpp"

// The lid of a manhole: object 0xBB. A ground pound makes it turn over so that the player falls through, a jump from below
// turns it the other way.
class Manhole : public StageEntity {
public:
    typedef bool (Manhole::*StateFunction)(void* arg);

    enum CollisionType {                    // who stands on it
        COLLISION_NONE,
        COLLISION_PLAYER,
        COLLISION_GROUND_POUND
    };

    StateFunction updateFunction;
    Model model;
    RotatingPlatform platform;
    fx32 roll;                              // angle; more than a turn while it goes round, down to 0
    u16 rollAngle;                          // while it sways: where in a swing it is, and how far that goes
    u16 rollAmplitude;
    s16 lastRotationX;
    s8 updateStep;
    bool playerJumping;                     // these two: a player that touches it in this frame
    bool playerGroundPounding;
    u8 rollTimer;                           // frames that it still sways, or until it can be hit again
    bool playerStanding;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Manhole() {}
    virtual bool updateMain();

    static void activeCallback(ActiveCollider& self, ActiveCollider& other);

    bool rollBackwardState(void* arg);      // from a jump
    bool rollForwardState(void* arg);       // from a ground pound
    bool solidState(void* arg);
    void updateRollingSound();              // each time it is level
    CollisionType getPlatformCollision();
    void updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    void startSwaying();
};
CHECK_SIZEOF(Manhole, 0x50C);

inline bool isSet(const Manhole::StateFunction& function) { return *(const u32*)&function != 0; }

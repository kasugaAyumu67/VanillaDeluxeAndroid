#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

class Player;

// A Broozer, a ghost that runs after the player and punches its way through blocks: object 0x78. It takes three stomps.
class Broozer : public StageEntity3DAnm {
public:
    typedef bool (Broozer::*StateFunction)();

    enum Animation {
        ANIMATION_WALK,
        ANIMATION_SEARCH,
        ANIMATION_HIT,
        ANIMATION_PUNCH
    };

    enum SearchAction {
        SEARCH_TURN_TO_FRONT,
        SEARCH_LOOK_RIGHT,
        SEARCH_LOOK_LEFT,
        SEARCH_FOUND,
        SEARCH_GIVE_UP
    };

    FxRect hitboxRect;
    const StateFunction* updateFunction;
    CollisionMgr::LineSensorH bottomSensor;
    CollisionMgr::PointSensor topSensor;
    CollisionMgr::LineSensorV sideSensor;
    fx32 animationSpeed;                    // while it runs
    fx32 homePositionX;                     // it walks to and fro around this
    u32 punchSoundTimer;
    s16 lookAngle;                          // never read
    u16 lookProgress;                       // to 0x8000: there and back
    u16 unk50C;
    u16 turningFlag;
    u16 searchTimer;                        // until it stops to look around
    u16 searchActionTimer;
    u16 searchAction;                       // SearchAction
    u16 hitCounter;
    u16 blockBreakCooldown;                 // it stands still after a brick
    u16 fogTimer;                           // of the flash after a stomp
    u16 unk51C;
    u16 attackFlag;                         // it runs or is about to; never read
    u16 unk520;
    u16 unk522;                             // counts down again and again while it runs; never read
    u16 turnTimer;                          // until it notices that the player is behind it
    u16 stunnedTimer;
    u8 searchingFlag;                       // never read
    s8 updateStep;                          // -1: the state ends

    Broozer() {}
    virtual s32 onCreate();
    virtual bool onPrepareResources();
    virtual ~Broozer();
    virtual bool updateMain();
    virtual bool updateDefeated();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onSlidingHit();
    virtual void onMegaHit();
    virtual void onMegaKicked();
    virtual void onStomped();
    virtual void onGroundPound();
    virtual void onBlueShellHit();
    virtual void onMegaWalkShockwave();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool stompedState();
    bool runState();
    bool alertState();                      // a hop before it runs
    bool searchState();
    bool turnState();
    bool walkState();

    bool updateTurnRotation();
    bool incrementAnimationSpeed(fx32 value);
    bool hasLeftCamera();
    void updatePunchSound();
    void setDefeated();
    void updateState();
    bool switchState(const StateFunction& function);
    bool isInState(const StateFunction& function) const { return updateFunction == &function; }

    static bool loadResources();
    static Object* construct();

    static const fx32 runVelocities[2];     // these two by direction
    static const fx32 walkVelocities[2];
    static const AcConfig acConfig;
    static const ActorProfile profile;
    static const StateFunction sWalk;
    static const StateFunction sStomped;
    static const StateFunction sRun;
    static const StateFunction sAlert;
    static const StateFunction sSearch;
    static const StateFunction sTurn;

private:
    void updateGround();
    void playPunchSound();
    bool isPlayerNear() const;
};
CHECK_SIZEOF(Broozer, 0x52C);

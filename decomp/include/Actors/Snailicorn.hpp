#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// Snailicorn, a snail with a horn: object 0x5B. It charges at players it hears walk; a stomp only makes it slide away.
class Snailicorn : public StageEntity3DAnm {
public:
    typedef bool (Snailicorn::*StateFunction)();

    enum ModelAnimation {
        ANIMATION_WALK,
        ANIMATION_TURN,
        ANIMATION_HIT
    };

    enum StompReaction {
        SLIDES_AT_ONCE,
        SLIDES_LANDED,                      // it was hopping
        SLIDES_FAST                         // the same, after a ground pound
    };

    FxRect hitbox;
    const StateFunction* updateFunction;
    const StateFunction* stompedFunction;   // the state it was in when it was stomped on
    fx32 animationSpeed;
    fx32 spawnY;                            // nothing reads it
    fx32 senseRangeX;
    fx32 landedSlideVelocity;
    fx32 landedSlideAccel;
    fx32 slideAccel;
    u16 stompReaction;                      // StompReaction
    u16 obstacleTurn;                       // bool: it turns because of a wall or an edge
    u16 turnedTimer;                        // it doesn't look for players until these two are over
    u16 chargedTimer;
    u16 stoppedTimer;
    u16 stateTimer;
    bool onSlipperyGround;                  // slipperyFlag of the frame before
    bool hopsOnSlipperyGround;
    s8 updateStep;

    virtual s32 onCreate();
    virtual bool onPrepareResources();
    virtual ~Snailicorn() {}
    virtual bool updateMain();
    virtual void onSlidingHit();
    virtual void onMegaKicked();
    virtual void onGroundPound();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    inline void updateHitbox();
    inline void turnAtWall();
    inline void turnAtEdge();
    inline void turnFromCharge(u16 time);   // it doesn't look for players for a time

    bool unusedState();
    bool stoppedState();
    bool stompedState();
    bool turnState();
    bool stopChargeState();
    bool chargeState();
    bool hopState();
    bool playerHeardState();
    bool walkState();
    bool idleState();
    void updateState();
    bool switchState(const StateFunction& function);
    bool isInState(const StateFunction& function) const { return updateFunction == &function; }

    bool seesPlayer();
    bool updateVisibility();                // true when it is gone
    void null();                            // called when it stands on the ground

    static bool loadResources();
    static Object* construct();

    static const fx32 chargeVelocitiesX[2];         // by direction
    static const fx32 walkVelocitiesX[2];
    static const fx32 chargeAccels[2];              // by slipperyFlag
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const AcConfig acConfig;

    static const StateFunction sIdle;
    static const StateFunction sWalk;
    static const StateFunction sUnused;
    static const StateFunction sStopped;
    static const StateFunction sStomped;
    static const StateFunction sTurn;
    static const StateFunction sStopCharge;
    static const StateFunction sCharge;
    static const StateFunction sHop;
    static const StateFunction sPlayerHeard;
    static const ActorProfile profile;
};
CHECK_SIZEOF(Snailicorn, 0x4FC);

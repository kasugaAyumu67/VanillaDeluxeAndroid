#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// Squiggler (object 0x7E): a sprout that turns out to be a small caterpillar. It comes out of the ground or a wall, looks around
// and crawls along the ground, walls and ceilings. Its position is the middle of its head, three round parts follow.
class Squiggler : public StageEntity3D {
public:
    typedef bool (Squiggler::*StateFunction)();

    enum { BODY_COUNT = 3 };
    enum { TRAIL_LENGTH = 128, VELOCITY_TRAIL_LENGTH = 64 };

    enum Setting { SETTING_EXIT = 0xF };

    enum ExitDirection { EXIT_UP, EXIT_DOWN, EXIT_RIGHT, EXIT_LEFT };

    enum LookStep { LOOK_AWAY = 0, LOOK_BACK = 2, LOOK_AT_PLAYER = 4, LOOK_END = 5 };

    enum CrawlStep {
        CRAWL,
        CRAWL_RAISE_HEAD,                   // it stops now and then
        CRAWL_WAIT,
        CRAWL_LOWER_HEAD,
        CRAWL_GATHER = 5,                   // before a corner
        CRAWL_CORNER
    };

    enum LandStep { LAND_BOUNCE, LAND_HEAD_LIES, LAND_LIES };

    struct TrailPlace {                     // indices in a trail
        u8 front;
        u8 middle;
        u8 back;

        void advance(s32 step)
        {
            front += step;
            front &= TRAIL_LENGTH - 1;
            middle += step;
            middle &= TRAIL_LENGTH - 1;
            back += step;
            back &= TRAIL_LENGTH - 1;
        }
    };

    Model sideModel;                        // for one that looks out of a wall
    Model bodyModel;
    CollisionMgr headCollisionMgr;          // for the front of its head, which leads
    Vec3 headPosition;
    Vec2 headTrail[TRAIL_LENGTH];           // where that was
    s32 trailStep;                          // 1 or -1, by direction
    TrailPlace headPlace;
    Vec2 tailTrail[TRAIL_LENGTH];           // the same for the tail, which stops at other times
    TrailPlace tailPlace;
    u8 unk1293;
    u8 straightFrames;                      // how long it has crawled straight on
    s8 tailDistance;                        // how far the tail is behind when it has caught up, in steps of the trail
    ActiveCollider tailCollider;
    const StateFunction* updateFunction;
    const StateFunction* lastUpdateFunction;
    Vec3 tailPosition;                      // of the last part
    Vec3 emergeAccel;
    Vec3 bodyPositions[BODY_COUNT];
    Vec3 velocityTrail[VELOCITY_TRAIL_LENGTH];      // in the air the tail does what the head did some frames ago
    s32 velocityTrailEnd;
    s32 velocityTrailBegin;
    fx32 cornerVelocity;
    fx32 exitEnd;                           // x or y where it is out
    u32 exitDirection;                      // ExitDirection
    u16 lookStep;                           // LookStep
    u16 moveStep;                           // CrawlStep or LandStep
    u16 timer;
    s16 surfaceAngle;                       // of what it crawls on, up to the next corner
    s16 loweredAngle;                       // of its head
    s16 raisedAngle;
    s8 updateStep;                          // -1: the state ends
    s8 stepCount;                           // looks, or steps of the tail
    u8 playerSide;                          // Direction: it looks there while manualTimerA runs
    u8 outside;                             // bool: the body isn't behind the ground any more
    u8 unk17C4;                             // bool: never read
    u8 looksOutSideways;                    // bool: drawn with sideModel
    u8 tailCatchesUp;                       // bool: the head waits for it

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Squiggler() {}
    virtual bool updateMain();
    virtual void onBlockHit();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);

    // Inline.
    bool exitsSideways() const { return exitDirection > EXIT_DOWN; }
    void beginDefeat();
    void setLook(u16 step);                 // after a pause
    void setLowered();
    void setMoveStep(u16 step, u16 time);
    void setTrailPoint(s32 index, fx32 x, fx32 y);
    void beginCrawl();
    void updateTailCollider();
    void crawl(fx32 speed);                 // the front of the head goes on, the head follows
    void turnAlongTrail();
    void moveTailAlongTrail();
    void stopForTail(u16 step);
    bool updateTailCatchUp();               // true when it just has
    void recordVelocity();
    void moveTailInAir();
    void updateBodyPositions();

    bool updateState();
    bool switchState(const StateFunction& function);
    bool waitState();
    bool emergeState();
    bool lookOutState();                    // still where it came out
    bool fallState();
    bool landState();
    bool lookAroundState();                 // on the ground
    bool crawlState();
    bool defeatedState();

    static bool loadResources();
    static Object* construct();

    static const StateFunction waitFunction;
    static const StateFunction emergeFunction;
    static const StateFunction lookOutFunction;
    static const StateFunction fallFunction;
    static const StateFunction landFunction;
    static const StateFunction lookAroundFunction;
    static const StateFunction crawlFunction;
    static const StateFunction defeatedFunction;

    // By ExitDirection.
    static const s16 exitRotationsY[4];
    static const s16 exitRotationsX[4];
    static const fx32 startOffsetsX[4];
    static const fx32 startOffsetsY[4];
    static const fx32 emergeAccelsX[4];
    static const fx32 emergeAccelsY[4];
    static const fx32 exitEndsX[4];
    static const fx32 fallOffsetsX[4];
    static const fx32 exitEndsY[4];

    static const CollisionMgr::PointSensor sideSensor;
    static const CollisionMgr::PointSensor centerSensor;
    static const AcConfig acConfig;
    static const AcConfig tailAcConfig;
    static const s16 sidewaysLookAngles[2];         // by direction
    static const VecFx32Pair surfaceWays[4];        // right, up, left, down; only the first and the third are used
    static const ActorProfile profile;
};
CHECK_SIZEOF(Squiggler, 0x17C8);

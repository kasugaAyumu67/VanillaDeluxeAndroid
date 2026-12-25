#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// A Spike Top, object 0x93: crawls around floors, walls and ceilings. A point on the surface goes first, and it follows
// on the way that the point has taken, so that it goes smoothly around corners.
class SpikeTop : public StageEntity {
public:
    typedef bool (SpikeTop::*StateFunction)(void* arg);

    enum Setting {
        SETTING_MOVE_DIRECTION = 1,
        SETTING_SURFACE_SHIFT = 4,          // Surface
        SETTING_SURFACE = 0x30
    };

    enum Surface {                          // where it sits on a tile: CollisionMgr::SurfaceDirection
        ON_TOP,
        ON_LEFT_SIDE,
        ON_BOTTOM,
        ON_RIGHT_SIDE,
        SURFACE_COUNT,
        ON_SIDES = 1                        // the bit
    };

    enum {
        TRAIL_LENGTH = 64,
        TRAIL_MIDDLE = TRAIL_LENGTH / 2,
        TRAIL_REACH = 28                    // from the middle to its front and its back
    };

    ModelAnm model;
    StateFunction updateFunction;
    Vec3 crawlPosition;                     // the point that goes first
    Vec2 trail[TRAIL_LENGTH];
    s32 trailStep;                          // the way through the trail: 1 or -1
    s8 updateStep;                          // -1: the state ends
    u8 frontIndex;                          // in the trail: where crawlPosition gets to
    u8 ownIndex;                            // where it is
    u8 backIndex;
    u8 moveDirection;                       // along the surface: 0 clockwise
    u8 surface;                             // Surface

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~SpikeTop() {}
    virtual bool updateMain();
    virtual bool updateDefeated();
    virtual bool updateDefeatedMega();
    virtual void onBlockHit();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);

    static bool loadResources();
    static Object* construct();

    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    bool crawlState(void* arg);
    bool turnState(void* arg);

    // By moveDirection.
    static const u8 backIndices[2];
    static const u8 frontIndices[2];
    static const s16 crossAngles[2];        // from the way it looks to the axis it tilts around
    static const fx32 crawlSpeeds[2];
    // By direction.
    static const s16 defeatedRotationSpeeds[2];
    static const s16 defeatedMegaRotationSpeeds[2];
    // By Surface.
    static const u8 surfaceDirections[SURFACE_COUNT];       // CollisionMgr::SurfaceDirection
    static const s32 viewOffsetsX[SURFACE_COUNT];
    static const s32 viewOffsetsY[SURFACE_COUNT];
    static const fx32 directionsY[SURFACE_COUNT];           // clockwise along it
    static fx32 directionsX[SURFACE_COUNT];
    static const fx32 positionOffsetsX[SURFACE_COUNT];      // from its place in the stage's file
    static const fx32 positionOffsetsY[SURFACE_COUNT];
    static const fx32 crawlOffsetsX[SURFACE_COUNT];
    static const fx32 crawlOffsetsY[SURFACE_COUNT];
    static const CollisionMgr::PointSensor sensor;          // for all sides
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    void followTrail();
    void loseSurface();
};
CHECK_SIZEOF(SpikeTop, 0x7C0);

inline bool isSet(const SpikeTop::StateFunction& function) { return *(const u32*)&function != 0; }

#pragma once

#include "Math/Vec.hpp"
#include "Physics/Layer.hpp"

class PlatformMgr;
class StageActor;

enum PlatformType {
    PLATFORM_ROTATING,
    PLATFORM_ROTATING_STEEP,        // catches by the distance to its surface instead of the height above it
    PLATFORM_SEGMENT,
    PLATFORM_SEGMENT_STEEP,
    PLATFORM_DEFORMING,
    PLATFORM_ROUND,
    PLATFORM_ROUND_INSIDE,
    PLATFORM_FLAT,
    PLATFORM_TYPE_COUNT
};

// A line that belongs to an actor and that others stand on: unlike a Collider it can slope, turn and bend.
class Platform {
public:
    enum Flag {
        CATCH_FROM_BELOW = 1,       // however far below its surface something is
        CATCH_FALLEN_THROUGH = 2,   // also what was above it in the frame before
        ONLY_WHEN_FASTER = 4,       // for those that rise: only when it rises faster
        CATCH_RISING = 8,
        KEEP_UPRIGHT = 0x10,        // those on it don't take over its slope
        MOVE_SIDEWAYS_ONLY = 0x40,
        LEDGE_RIGHT = 0x80,         // walkers don't turn around at this end
        LEDGE_LEFT = 0x100,
        ONLY_PLAYERS = 0x200,
        EXACT_RIGHT = 0x400,        // no wider for those that are wide
        EXACT_LEFT = 0x800,
        BURSTS_FIREBALLS = 0x1000,
        CATCH_DEEP = 0x2000,        // 16 pixels below its surface instead of 8
        LEVEL_GROUND = 0x4000       // like flat ground for those on it, whatever its angle is
    };

    enum Status {
        GROUND_POUNDED = 1
    };

    enum CarryMode {
        CARRY_ON_SURFACE,           // those on it stay at their place of the line
        CARRY_BY_STEP               // they move as far as it does
    };

    StageActor* owner;
    Platform* prev;
    Platform* next;
    PlatformMgr* managers;          // of those that stand on it: a list
    Vec2 pointEnd;                  // the right end, in the stage
    Vec2 pointStart;                // the left end
    Vec2 pointStep;                 // from start to end
    Vec2 lastStart;                 // in the frame before
    fx32 length;
    fx32 rise;                      // how far it went up in this frame
    s16 angle;                      // of its slope
    u16 flags;                      // Flag
    u8 type;                        // PlatformType
    u8 carryMode;                   // CarryMode
    bool linked;
    u8 layerID;                     // CollisionLayer
    u8 status;                      // Status, for one frame
    u8 modifier;                    // TileModifier its surface acts as
    u16 unk56;

    Platform();
    virtual ~Platform();
    virtual void update();              // every frame, after its owner moved
    virtual void resolveCollision();    // takes those on it along
    virtual void func5();

    void follow() { update(); }         // through the table, as the game does it even with a platform that is a member
    void reset();
    void link();
    void unlink();

    static Platform* listHead;
    static Platform* listTail;
};
CHECK_SIZEOF(Platform, 0x58);

// A straight line between two points of the actor.
class SegmentPlatform : public Platform {
public:
    Vec2 start;                     // from the owner's position
    Vec2 end;

    SegmentPlatform();
    virtual ~SegmentPlatform() {}
    virtual void update();

    void init(StageActor* owner, const Vec2& a, const Vec2& b);
    void init(StageActor* owner, fx32 ax, fx32 ay, fx32 bx, fx32 by);
    void setPoints(Vec2* a, Vec2* b);
    void setPoints(fx32 ax, fx32 ay, fx32 bx, fx32 by);
};
CHECK_SIZEOF(SegmentPlatform, 0x70);

struct RotatingPlatformInfo {
    fx32 x;
    fx32 y;
    fx32 height;
    fx32 right;
    fx32 left;
    s16 angle;
    u8 layerID;
};
CHECK_SIZEOF(RotatingPlatformInfo, 0x18);

// A line that turns around a point.
class RotatingPlatform : public Platform {
public:
    Vec2 center;                    // from the owner's position
    fx32 height;                    // from the center to the line
    fx32 right;                     // the ends, along the line
    fx32 left;

    RotatingPlatform();
    virtual ~RotatingPlatform() {}
    virtual void update();

    void init(StageActor* owner, fx32 x, fx32 y, fx32 height, fx32 right, fx32 left, s16 angle, u8 layerID, const Vec3* scale);
    void init(StageActor* owner, const RotatingPlatformInfo& info, const Vec3* scale);
    void setHeight(fx32 height, fx32 scale);
    void setRight(fx32 right);
    void setLeft(fx32 left);
    void setBase(fx32 left, fx32 right);
};
CHECK_SIZEOF(RotatingPlatform, 0x70);

// A circle or a part of one, to stand on or in.
class RoundPlatform : public Platform {
public:
    Vec2 center;                    // from the owner's position
    Vec2 middle;                    // the center in the stage, once it has turned
    Vec2 centerFromPivot;           // what turns with the angle
    fx32 radius;
    s32 arcRight;                   // the angles it covers: to the right of its own angle, in full circle units
    s32 arcLength;                  // and altogether
    s16 lastAngle;
    bool outside;                   // stood on, not in
    bool hasPivot;                  // it doesn't turn around its center

    RoundPlatform();
    virtual ~RoundPlatform() {}
    virtual void update();
    virtual void resolveCollision();
    virtual void func5();

    void init(StageActor* owner, fx32 radius, fx32 centerX, fx32 centerY, fx32 pivotX, fx32 pivotY, s16 angle, s32 arcRight,
              s32 arcLeft, bool outside);
};
CHECK_SIZEOF(RoundPlatform, 0x8C);

// A line that bends in two places, such as a rope that gives way.
class DeformingPlatform : public Platform {
public:
    Vec2 start;                     // from the owner's position
    Vec2 end;
    Vec2 bendPoint1Abs;
    Vec2 bendPoint2Abs;
    Vec2 bendPoint1;                // from the start; y from the straight line
    Vec2 bendPoint2;

    DeformingPlatform();
    virtual ~DeformingPlatform() {}
    virtual void update();
    virtual void func5();

    void init(StageActor* owner, const Vec2& a, const Vec2& b, const Vec2& bendPoint1, const Vec2& bendPoint2);
    void setPoints(const Vec2& a, const Vec2& b);
};
CHECK_SIZEOF(DeformingPlatform, 0xA0);

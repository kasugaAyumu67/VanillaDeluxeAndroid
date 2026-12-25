#pragma once

#include "Math/Vec.hpp"

class PendulumController;
class StageActor;

// Something swinging that players can hold on to and climb.
class Pendulum {
public:
    enum Type {
        STRAIGHT,
        ROPE
    };

    enum Flag {
        FLAG_1 = 1,                 // at the top climbing returns AT_TOP_2 instead of AT_TOP
        HELD_AT_END = 2,            // nobody slides off its lower end
        NO_CLIMBING = 4
    };

    enum DirFlag {                  // where someone took hold of it since its last update
        GRABBED_FROM_LEFT = 1,
        GRABBED_FROM_RIGHT = 2
    };

    StageActor* owner;
    Pendulum* prev;
    Pendulum* next;
    PendulumController* activeController;       // the last one that took hold, the others by nextController
    fx32 length;
    fx32 velocityX;                 // of the one that took hold last
    s16 angleDiff;                  // since the frame before
    u16 unk1E;                      // unk25 is 1: an angle that chooses the picture of the player's animation
    u8 type;
    bool linked;
    u8 filterID;                    // only for controllers with the same one
    u8 flags;
    u8 dirFlags;
    u8 unk25;                       // 1: the player hangs on it and swings along

    static Pendulum* listHead;
    static Pendulum* listTail;

    Pendulum();
    virtual ~Pendulum();
    virtual s16 getAngle();

    void link();                    // from now on it can be found
    void unlink();
    void clearLinks();
    void addController(PendulumController* controller);     // unless it is there
};
CHECK_SIZEOF(Pendulum, 0x28);

class StraightPendulum : public Pendulum {
public:
    Vec2 top;
    Vec2 end;
    Vec2 offset;                    // from the owner to the point it turns around
    fx32 topHeight;                 // from there
    fx32 endHeight;
    u32 unk54;
    s16 angle;

    StraightPendulum() {}
    virtual ~StraightPendulum() {}
    virtual s16 getAngle();

    void init(StageActor* owner, fx32 offsetX, fx32 offsetY, fx32 topHeight, fx32 endHeight, s16 angle, u8 filterID,
              const Vec3* scale, u8 flags, u8 unk25);       // scale may be NULL
    bool update();                  // always false
    void setAngle(s16 angle);
    void moveControllers();         // their owners, to where they hold it
    void moveController(PendulumController* controller);
};
CHECK_SIZEOF(StraightPendulum, 0x5C);

// Hangs down in three segments.
class RopePendulum : public Pendulum {
public:
    enum { SEGMENT_COUNT = 3 };

    Vec2 joints[SEGMENT_COUNT + 1];
    fx32 lengths[SEGMENT_COUNT];
    s16 angles[SEGMENT_COUNT];

    RopePendulum() {}
    virtual ~RopePendulum() {}
    virtual s16 getAngle();         // of the first segment

    void init(StageActor* owner, fx32 length0, fx32 length1, fx32 length2, s16 angle0, s16 angle1, s16 angle2,
              u8 filterID, const Vec3* scale, u8 flags, u8 unk25);
    void setLengths(fx32 length0, fx32 length1, fx32 length2, const Vec3* scale);
    void setAngles(s16 angle0, s16 angle1, s16 angle2);
    s16 getSegmentAngle(s32 segment);
    bool update();
    void moveControllers();
};
CHECK_SIZEOF(RopePendulum, 0x6C);

// How an actor holds a pendulum.
class PendulumController {
public:
    enum ClimbResult {
        CLIMBING = 0,
        AT_TOP = 1,
        LET_GO = 2,                 // slid off the lower end, or holds nothing
        AT_TOP_2 = 4,
        AT_END = 8
    };
    typedef u32 (PendulumController::*ClimbFunction)(fx32 distance);
    typedef bool (PendulumController::*GrabFunction)(Pendulum* pendulum);

    StageActor* owner;
    PendulumController* nextController;
    Pendulum* grabbedPendulum;
    Pendulum* attachedPendulum;     // the same, and for some frames after letting go: it can't be taken hold of again
    fx32 grabHeight;                // where it holds: up from the end of a straight one, down from the top of a rope
    fx32 segmentRestore;            // down from the top of the segment
    u8 unk18;
    u8 filterID;
    u8 grabbedSegment;
    u8 detachedTimer;

    PendulumController() { reset(); }
    void reset();
    void init(StageActor* owner, u8 filterID);
    bool grab();                    // the first one in reach
    void update();
    u32 climb(fx32 distance);       // up; returns ClimbResult
    void letGo();
    s16 getAngle();                 // of the place it holds

private:
    bool tryGrab(Pendulum* pendulum);
    bool tryGrabStraight(Pendulum* pendulum);
    bool tryGrabRope(Pendulum* pendulum);
    u32 climbStraight(fx32 distance);
    u32 climbRope(fx32 distance);
};
CHECK_SIZEOF(PendulumController, 0x1C);

inline void Pendulum::addController(PendulumController* controller)
{
    for (PendulumController* other = activeController; other != NULL; other = other->nextController) {
        if (other == controller)
            return;
    }
    controller->nextController = activeController;
    activeController = controller;
}

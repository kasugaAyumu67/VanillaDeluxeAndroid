#pragma once

#include "Math/Vec.hpp"

// A rope between two points that hangs through to one side when they are closer than it is long.
class BentRope {
public:
    enum {
        CORNER_COUNT = 3,
        PIECE_POINTS = 8,
        CURVE_POINTS = 9
    };

    Vec2 corners[CORNER_COUNT];                 // that the curve bends around
    Vec2 curve[CURVE_POINTS];
    Vec2 end;                                   // from its beginning
    fx32 length;
    fx32 distance;                              // between beginning and end
    u16 angle;                                  // from the beginning to the end
    u8 side;                                    // where it bends to: only the lowest bit counts

    void draw(const Vec3& position);
    void setup(fx32 ropeLength, fx32 endDistance, s32 endAngle, s32 bendSide);
    void updateCorners();
};
CHECK_SIZEOF(BentRope, 0xA8);

// What object 0xFA, a "?" block, hangs on (ov098): it swings, and the block bounces up along the rope.
class SwingingRope : public BentRope {
public:
    typedef void (SwingingRope::*StateFunction)();

    Vec3 position;                              // of its top
    StateFunction state;
    fx32 height;                                // from the top to the block
    fx32 maxHeight;
    fx32 bounceHeight;                          // how much closer the block comes when it bounces
    fx32 bounceChange;                          // added in every frame
    fx32 jumpVelocity;                          // the block jumps when it is hit
    fx32 jumpHeight;
    fx32 topWhenGone;                           // position.y then
    u16 swingAngle;
    u16 swingSpeed;
    u16 bounceAngle;
    u16 lastBounceAngle;
    u16 direction;                              // from the top to the block
    s16 swingWidth;                             // an angle
    bool swingsRandomly;                        // a new speed with each bounce
    bool bounceEnds;                            // else it goes on
    bool gone;

    void init(const Vec3& top, fx32 startHeight, fx32 fullHeight);
    void update();
    void render();
    void getBlockPosition(Vec2& block);         // from the top

    void drop(bool randomly, bool ends);        // from the first height to the full one
    void hit();
    void withdraw();

private:
    void updateWithdrawal();
    void updateLastBounces();
    void updateBounces();
    void updateDrop();
    void updateHanging();
    void slowSwing(s32 shift, s32 step);
    void updateJump();
    void updateDirection();
    void updateHeight();
    fx32 updateBounceHeight();
};
CHECK_SIZEOF(SwingingRope, 0xEC);

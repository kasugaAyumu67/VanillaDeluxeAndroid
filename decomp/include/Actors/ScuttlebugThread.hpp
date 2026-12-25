#pragma once

#include "Math/Vec.hpp"

// The white thread that a Scuttlebug (object 0x75, ov080) comes down on. When it is let go it curls up into a wave.
class ScuttlebugThread {
public:
    typedef void (ScuttlebugThread::*StateFunction)();

    enum {
        CORNER_COUNT = 4,
        PIECE_POINTS = 4,                       // of the curve, for each two corners after the first two
        CURVE_POINTS = 9
    };

    Vec2 corners[CORNER_COUNT];                 // that the wave bends around
    Vec2 curve[CURVE_POINTS];
    Vec3 position;                              // of its top
    Vec3 offset;                                // from there to its end
    StateFunction updateFunction;
    StateFunction drawFunction;
    fx32 velocity;
    fx32 length;
    fx32 targetLength;
    fx32 halfWidth;                             // of the wave
    u16 angle;
    u16 swingAngle;
    u16 curlAngle;                              // 0x4000 when the wave is flat
    bool curledUp;

    void init(const Vec3& top);
    void update();
    void render();
    void letGo();
    Vec3 getEnd();

    // What it does while something is on it, by the Scuttlebug.
    void swing();
    void fall();

private:
    void curlUp();
    void rest();
    void drawStraight();
    void drawCurve();
};
CHECK_SIZEOF(ScuttlebugThread, 0xE4);

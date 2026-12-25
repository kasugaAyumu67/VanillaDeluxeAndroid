#pragma once

#include "Math/Vec.hpp"

// The white rope that object 0x102, a "?" block at its end, hangs on (ov098). Its links pull on each other sideways, so a
// hit runs through it, and it stretches and springs back.
class HangingRope {
public:
    typedef void (HangingRope::*DrawFunction)();

    enum { POINT_COUNT = 31 };              // from the top to the end

    enum Whip {                             // when the end has fallen as far as the rope reaches
        WHIP_NONE,
        WHIP_AT_FULL_LENGTH,                // it hasn't yet
        WHIP_BEGUN
    };

    Vec3 position;                          // of a point as far below the top as the rope is at first
    Vec2 vertices[POINT_COUNT][2];          // its right and left edge, from the position
    fx32 offsets[POINT_COUNT];              // of each point to the side
    fx32 velocities[POINT_COUNT];
    fx32 bends[POINT_COUNT];                // how far each point is from the middle of its neighbors
    fx32 whipForce;
    DrawFunction draw;
    fx32 linkHeight;                        // the distance between two points, downward
    fx32 linkLength;                        // and along the rope
    fx32 targetLinkLength;
    s16 lengthVelocity;
    s16 straightness;                       // the cosine of its average slope
    u8 unk488;
    bool falls;                             // the end is let go and bounces at the full length, else it springs there
    u8 whip;                                // Whip

    void init(const Vec3& top, bool falling);
    void update();
    void render();
    void pull();

    // Where something is that hangs distance below the end, and how it is turned.
    void getEnd(fx32& x, fx32& y, s16& angle, fx32 distance);

private:
    void drawStrip();
    void updateVertices();
    void updateOffsets();
    void updateLength();
};
CHECK_SIZEOF(HangingRope, 0x48C);

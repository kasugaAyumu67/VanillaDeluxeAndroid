// ov010
#include "Actors/HangingRope.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Nitro/G3d.hpp"

#define TOP FX32(120)                       // above the position
#define HALF_WIDTH FX32(1)
#define ROPE_SCALE FX32(64)
#define ABOVE_SCREEN FX32(128)              // the strip begins that much higher

#define STIFFNESS FX32(0.05)                // between neighbors
#define CENTERING FX32(-0.005)
#define SMOOTHING FX32(0.3)
#define DAMPING FX32(0.9)                   // of the first point, less for each further one
#define DAMPING_STEP FX32(0.003)
#define WHIP_POINTS 9                       // at the end
#define WHIP_ANGLE 0x71C

#define GRAVITY 0x20
#define BOUNCE FX32(0.75)
#define SPRING FX32(0.003)
#define SPRING_DAMPING FX32(0.97)

void HangingRope::pull()
{
    lengthVelocity = FX32(-0.0625);
    whip = WHIP_AT_FULL_LENGTH;
}

void HangingRope::render()
{
    (this->*draw)();
}

void HangingRope::getEnd(fx32& x, fx32& y, s16& angle, fx32 distance)
{
    const Vec2* end = vertices[POINT_COUNT - 1];
    const Vec2& above = vertices[POINT_COUNT - 6][1];
    angle = FX_Atan2Idx(end[1].x - above.x, above.y - end[1].y);
    x = ((end[1].x + end[0].x) >> 1) + (FX_Mul(distance, FX_Sin(angle)) << 3) + position.x;
    y = -(-end[1].y + (FX_Mul(distance, FX_Cos(angle)) << 3)) + position.y;
}

void HangingRope::update()
{
    updateLength();
    updateOffsets();
    updateVertices();
}

void HangingRope::init(const Vec3& top, bool falling)
{
    falls = falling;
    position.x = top.x;
    position.y = top.y + TOP;
    position.z = top.z;
    MI_CpuClear32(offsets, sizeof(offsets));
    MI_CpuClear32(velocities, sizeof(velocities));
    MI_CpuClear32(bends, sizeof(bends));
    whipForce = 0;
    linkHeight = FX32(1);
    lengthVelocity = 0;
    linkLength = FX32(1);
    targetLinkLength = FX32(1);
    straightness = FX32(1);
    unk488 = 0;
    whip = WHIP_AT_FULL_LENGTH;
    updateVertices();
    draw = &HangingRope::drawStrip;
}

static inline fx16 toRope(fx32 value) { return value >> 6; }

void HangingRope::drawStrip()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    G3_Translate(position.x, position.y, position.z);
    G3_Scale(ROPE_SCALE, ROPE_SCALE, ROPE_SCALE);
    G3_MaterialColorDiffAmb(GX_COLOR_WHITE, 0, true);
    G3_MaterialColorSpecEmi(0, 0, false);
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31, 0);
    G3_TexImageParam(0);

    fx16 top = toRope(vertices[0][0].y + ABOVE_SCREEN);
    G3_Begin(GX_BEGIN_QUAD_STRIP);
    G3_Vtx(toRope(vertices[0][0].x), top, 0);
    G3_VtxXY(toRope(vertices[0][1].x), top);
    for (s32 i = 0; i < POINT_COUNT; i++) {
        G3_VtxXY(toRope(vertices[i][0].x), toRope(vertices[i][0].y));
        G3_VtxXY(toRope(vertices[i][1].x), toRope(vertices[i][1].y));
    }
    G3_End();
}

void HangingRope::updateVertices()
{
    fx32 height = linkHeight;
    fx32 y = -TOP;
    for (s32 i = 0; i < POINT_COUNT; i++) {
        vertices[i][0].x = offsets[i] + HALF_WIDTH;
        vertices[i][0].y = y;
        vertices[i][1].x = offsets[i] - HALF_WIDTH;
        vertices[i][1].y = y;
        y -= height;
    }
}

void HangingRope::updateOffsets()
{
    for (s32 i = 1; i < POINT_COUNT; i++)
        velocities[i] += FX_Mul(offsets[i], CENTERING) + FX_Mul(offsets[i - 1] - offsets[i], STIFFNESS);

    bends[0] = 0;
    for (s32 i = 1; i < POINT_COUNT - 1; i++) {
        velocities[i] += FX_Mul(offsets[i + 1] - offsets[i], STIFFNESS);
        bends[i] = offsets[i - 1] / 2 + offsets[i + 1] / 2 - offsets[i];
    }
    bends[POINT_COUNT - 1] = offsets[POINT_COUNT - 2] - offsets[POINT_COUNT - 1];

    if (whipForce != 0) {
        fx32 force = FX_Mul(whipForce, linkHeight);
        s32 angle = 0;
        for (s32 i = POINT_COUNT - 1; i >= POINT_COUNT - WHIP_POINTS; i--) {
            fx32 whipVelocity = FX_Mul(force, FX_Cos(angle));
            fx32 velocity = velocities[i] + whipVelocity;
            if (whipVelocity < 0) {
                if (whipVelocity > velocity)
                    velocity = whipVelocity;
            } else if (whipVelocity < velocity) {
                velocity = whipVelocity;
            }
            velocities[i] = velocity;
            angle += WHIP_ANGLE;
        }
    }

    // Further down the points can move faster.
    fx32 width = 0;
    fx32 damping = DAMPING;
    fx32 limit = FX_Mul(linkHeight, STIFFNESS);
    for (s32 i = 1; i < POINT_COUNT; i++) {
        fx32 velocity = FX_Mul(velocities[i], damping);
        if (velocity < 0) {
            if (offsets[i] < 0 && velocity < -limit)
                velocity = -limit;
        } else {
            if (offsets[i] > 0 && velocity > limit)
                velocity = limit;
        }
        velocities[i] = velocity;
        offsets[i] += velocity;
        limit += FX_Mul(linkHeight, STIFFNESS);
        offsets[i] += FX_Mul(bends[i], SMOOTHING);
        width += MATH_ABS(offsets[i - 1] - offsets[i]);
        damping += DAMPING_STEP;
    }
    straightness = FX_Cos(FX_Atan2Idx(width, linkHeight * (POINT_COUNT - 1)));
}

void HangingRope::updateLength()
{
    s32 velocity = lengthVelocity;
    fx32 length = linkLength + velocity;
    if (falls) {
        if (whip == WHIP_BEGUN) {
            whip = WHIP_NONE;
            whipForce = 0;
        }
        if (length > targetLinkLength) {
            length = targetLinkLength;
            velocity = FX_Mul(-velocity, BOUNCE);
            if (whip == WHIP_AT_FULL_LENGTH) {
                whip = WHIP_BEGUN;
                whipForce = FX32(0.25);
            }
        }
        velocity += GRAVITY;
    } else {
        velocity = FX_Mul(velocity + FX_Mul(targetLinkLength - length, SPRING), SPRING_DAMPING);
    }
    lengthVelocity = velocity;
    linkLength = length;
    linkHeight = FX_Mul(length, straightness);
}

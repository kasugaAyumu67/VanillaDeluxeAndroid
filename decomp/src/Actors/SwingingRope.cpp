// ov010
#include "Actors/SwingingRope.hpp"
#include "Game/Game.hpp"
#include "Math/Curve.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Nitro/G3d.hpp"

#define ROPE_SCALE FX32(64)
#define HALF_WIDTH FX32(1)
#define ABOVE_SCREEN FX32(128)              // the rope begins that much higher
#define DOWN (-0x4000)
#define QUARTER 0x4000

#define DEFAULT_HEIGHT FX32(64)
#define DEFAULT_FULL_HEIGHT FX32(128)
#define SWING_SPEED 0x100
#define SWING_WIDTH 0x1000
#define BOUNCE_SPEED 0x180
#define BOUNCE_CHANGE FX32(-0.25)
#define JUMP_VELOCITY FX32(2)
#define GRAVITY FX32(0.25)

static inline fx16 toRope(fx32 value) { return value >> 6; }

void BentRope::draw(const Vec3& position)
{
    const Vec2* last = Curve::bendPoints(corners, corners + CORNER_COUNT, curve, PIECE_POINTS, FX32(1) / PIECE_POINTS);
    const Vec2* point = curve;
    G3_Translate(position.x, position.y, position.z);
    G3_Scale(ROPE_SCALE, ROPE_SCALE, ROPE_SCALE);
    G3_MaterialColorDiffAmb(GX_COLOR_WHITE, 0, true);
    G3_MaterialColorSpecEmi(0, 0, false);
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31, 0);
    G3_TexImageParam(0);
    G3_Begin(GX_BEGIN_QUAD_STRIP);
    fx16 top = toRope(point->y + ABOVE_SCREEN);
    G3_Vtx(toRope(point->x + HALF_WIDTH), top, 0);
    G3_VtxXY(toRope(point->x - HALF_WIDTH), top);
    for (; point < last; point++) {
        G3_VtxXY(toRope(point->x + HALF_WIDTH), toRope(point->y));
        G3_VtxXY(toRope(point->x - HALF_WIDTH), toRope(point->y));
    }
    G3_End();
}

void BentRope::setup(fx32 ropeLength, fx32 endDistance, s32 endAngle, s32 bendSide)
{
    length = ropeLength;
    distance = endDistance;
    angle = endAngle;
    side = bendSide;
    updateCorners();
}

void BentRope::updateCorners()
{
    fx32 cosine = FX_Cos(angle);
    fx32 sine = FX_Sin(angle);
    end.x = FX_Mul(distance, cosine);
    end.y = FX_Mul(distance, sine);

    fx32 halfLength = length >> 1;
    fx32 halfDistance = distance >> 1;
    fx32 square = FX_Mul(halfLength, halfLength) - FX_Mul(halfDistance, halfDistance);
    if (square < 0)
        square = 0;
    fx32 bend = FX_Sqrt(square);
    if ((side & 1) != 0)
        bend = -bend;
    corners[1].x = FX_Mul(bend, sine);
    corners[1].y = FX_Mul(bend, -cosine);
    corners[1].x += end.x >> 1;
    corners[1].y += end.y >> 1;

    // The curve goes through the middle between two corners: these are the beginning and the end.
    corners[0].x = -corners[1].x;
    corners[0].y = -corners[1].y;
    Vec2 toEnd = end.sub(corners[1]);
    corners[2].x = toEnd.x;
    corners[2].y = toEnd.y;
    corners[2].x <<= 1;
    corners[2].y <<= 1;
    corners[2].x += corners[1].x;
    corners[2].y += corners[1].y;
}

void SwingingRope::withdraw()
{
    state = &SwingingRope::updateWithdrawal;
}

void SwingingRope::hit()
{
    if (jumpHeight != 0)
        return;
    state = &SwingingRope::updateLastBounces;
    bounceChange = BOUNCE_CHANGE;
    bounceHeight = maxHeight - height;
    swingSpeed = SWING_SPEED;
    bounceAngle = 0;
    lastBounceAngle = 0;
    jumpVelocity = JUMP_VELOCITY;
}

void SwingingRope::drop(bool randomly, bool ends)
{
    state = &SwingingRope::updateDrop;
    swingsRandomly = randomly;
    bounceEnds = ends;
}

void SwingingRope::getBlockPosition(Vec2& block)
{
    block.x = end.x;
    block.y = end.y;
    block.y += jumpHeight;
}

void SwingingRope::render()
{
    if (gone)
        return;
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    draw(position);
}

void SwingingRope::update()
{
    swingAngle += swingSpeed;
    (this->*state)();
    distance = height;
    angle = direction;
    updateCorners();
    updateJump();
}

void SwingingRope::init(const Vec3& top, fx32 startHeight, fx32 fullHeight)
{
    position.x = top.x;
    position.y = top.y;
    position.z = top.z;
    if (startHeight == 0)
        startHeight = DEFAULT_HEIGHT;
    if (fullHeight == 0)
        fullHeight = DEFAULT_FULL_HEIGHT;
    height = startHeight;
    maxHeight = fullHeight;
    bounceHeight = fullHeight - startHeight;
    bounceChange = 0;
    swingsRandomly = false;
    bounceEnds = false;
    jumpVelocity = 0;
    jumpHeight = 0;
    state = &SwingingRope::updateHanging;
    swingAngle = 0;
    swingSpeed = SWING_SPEED;
    bounceAngle = 0;
    lastBounceAngle = 0;
    direction = DOWN;
    swingWidth = 0;
    topWhenGone = position.y + FX32(16);
    gone = false;
    setup(fullHeight - FX32(1), height, direction, 0);
}

void SwingingRope::updateWithdrawal()
{
    fx32 newHeight = height - ((height >> 3) + FX32(0.125));
    if (newHeight < 0)
        newHeight = 0;
    height = newHeight;
    fx32 top = position.y + ((topWhenGone - position.y) >> 3) + FX32(0.125);
    if (top > topWhenGone)
        top = topWhenGone;
    position.y = top;
    slowSwing(3, 2);
    updateDirection();
    if (height <= 0 && swingWidth == 0 && position.y >= topWhenGone)
        gone = true;
}

// The rope is straight, and then bends to the other side, a quarter and three quarters through each bounce.
static inline bool isStraight(u16 lastAngle, u16 angle)
{
    return (lastAngle < QUARTER && angle >= QUARTER) || (lastAngle < 3 * QUARTER && angle >= 3 * QUARTER);
}

void SwingingRope::updateLastBounces()
{
    bounceAngle += BOUNCE_SPEED;
    updateHeight();
    slowSwing(7, 2);
    if (isStraight(lastBounceAngle, bounceAngle))
        side++;
    updateDirection();
    lastBounceAngle = bounceAngle;
}

void SwingingRope::updateBounces()
{
    bounceAngle += BOUNCE_SPEED;
    updateHeight();
    if (isStraight(lastBounceAngle, bounceAngle)) {
        side++;
        if (swingsRandomly)
            swingSpeed = (s32)Net::getRandom() >> 22;       // either way
    }
    updateDirection();
    lastBounceAngle = bounceAngle;
}

void SwingingRope::updateDrop()
{
    bounceAngle += BOUNCE_SPEED;
    updateHeight();
    if (bounceAngle >= QUARTER) {
        side++;
        swingAngle = 0;
        if (bounceEnds) {
            state = &SwingingRope::updateLastBounces;
            bounceChange = BOUNCE_CHANGE;
        } else {
            swingWidth = SWING_WIDTH;
            state = &SwingingRope::updateBounces;
        }
    } else {
        s16 width = swingWidth;
        if (width < 0)
            width = 0;
        swingWidth = width;
        updateDirection();
    }
    lastBounceAngle = bounceAngle;
}

void SwingingRope::updateHanging()
{
    updateDirection();
}

void SwingingRope::slowSwing(s32 shift, s32 step)
{
    s16 back = -swingWidth;
    s16 size = MATH_ABS(back);
    s16 change = step + (s16)(size >> shift);
    if (back < 0)
        change = -change;
    s16 width = swingWidth + change;
    if ((s16)(back ^ (s16)-width) < 0)          // past the middle
        width = 0;
    swingWidth = width;
}

void SwingingRope::updateJump()
{
    fx32 velocity = jumpVelocity - GRAVITY;
    if (velocity < -JUMP_VELOCITY)
        velocity = -JUMP_VELOCITY;
    jumpVelocity = velocity;
    fx32 newHeight = jumpHeight + velocity;
    if (newHeight < 0)
        newHeight = 0;
    jumpHeight = newHeight;
}

void SwingingRope::updateDirection()
{
    direction = (FX_Sin(swingAngle) * (u16)swingWidth >> 12) + DOWN;
}

void SwingingRope::updateHeight()
{
    fx32 rise = FX_Mul(updateBounceHeight(), FX_Sin(bounceAngle + DOWN));
    if (rise > 0)
        rise = -rise;
    height = rise + maxHeight;
}

fx32 SwingingRope::updateBounceHeight()
{
    fx32 newHeight = bounceHeight + bounceChange;
    if (newHeight < 0)
        newHeight = 0;
    bounceHeight = newHeight;
    return newHeight;
}

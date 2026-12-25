// ov010
#include "Actors/ScuttlebugThread.hpp"
#include "Game/Game.hpp"
#include "Math/Curve.hpp"
#include "Nitro/G3d.hpp"

#define THREAD_SCALE FX32(32)
#define HALF_WIDTH FX32(1)
#define ABOVE_SCREEN FX32(128)              // the thread begins that much higher
#define FLAT 0x4000
#define DOWN (-0x4000)

#define SWING_SPEED 0x400
#define GRAVITY FX32(0.25)
#define FALL_SPEED FX32(4)
#define BOUNCE FX32(-0.75)

void ScuttlebugThread::letGo()
{
    halfWidth = length >> 1;
    updateFunction = &ScuttlebugThread::curlUp;
}

Vec3 ScuttlebugThread::getEnd()
{
    return Vec3::add(offset, position);
}

void ScuttlebugThread::render()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    G3_Translate(position.x, position.y, position.z);
    G3_Scale(THREAD_SCALE, THREAD_SCALE, THREAD_SCALE);
    G3_MaterialColorDiffAmb(GX_COLOR_WHITE, 0, true);
    G3_MaterialColorSpecEmi(0, 0, false);
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31, 0);
    G3_TexImageParam(0);
    (this->*drawFunction)();
}

void ScuttlebugThread::update()
{
    (this->*updateFunction)();
}

void ScuttlebugThread::init(const Vec3& top)
{
    position.x = top.x;
    position.y = top.y;
    position.z = top.z;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    updateFunction = &ScuttlebugThread::rest;
    drawFunction = &ScuttlebugThread::drawStraight;
    velocity = 0;
    length = 0;
    targetLength = 0;
    angle = 0;
    swingAngle = 0;
    curlAngle = 0;
    curledUp = false;
}

void ScuttlebugThread::curlUp()
{
    u16 curl = curlAngle;
    curl += ((u16)(FLAT - curl) >> 4) + 0x40;
    if (curl >= FLAT) {
        curledUp = true;
        curl = FLAT;
        updateFunction = &ScuttlebugThread::rest;
    }
    curlAngle = curl;

    // A zigzag with corners on both sides, turned by the thread's angle.
    fx32 y = FX_Mul(halfWidth, FX_Sin(curl + DOWN));
    fx32 x = FX_Mul(halfWidth, FX_Cos(curl + DOWN));
    corners[0].x = -x >> 1;
    corners[0].y = -y >> 1;
    for (s32 i = 1; i < CORNER_COUNT; i++) {
        corners[i].x = corners[i - 1].x;
        corners[i].y = corners[i - 1].y;
        corners[i].x += x;
        x = -x;
        corners[i].y += y;
    }
    fx32 sine = FX_Sin(angle);
    fx32 cosine = FX_Cos(angle);
    for (s32 i = 0; i < CORNER_COUNT; i++) {
        fx32 cornerX = corners[i].x;
        fx32 cornerY = corners[i].y;
        corners[i].x = FX_Mul(cornerX, cosine) - FX_Mul(cornerY, sine);
        corners[i].y = FX_Mul(cornerX, sine) + FX_Mul(cornerY, cosine);
    }
    drawFunction = &ScuttlebugThread::drawCurve;
}

void ScuttlebugThread::swing()
{
    swingAngle += SWING_SPEED;
    angle = FX_Sin(swingAngle) >> 3;
    length = targetLength;
    offset.x = FX_Mul(length, FX_Cos(angle + DOWN));
    offset.y = FX_Mul(length, FX_Sin(angle + DOWN));
}

void ScuttlebugThread::fall()
{
    fx32 speed = velocity + GRAVITY;
    if (speed > FALL_SPEED)
        speed = FALL_SPEED;
    fx32 newLength = length + speed;
    if (newLength >= targetLength) {
        newLength = targetLength;
        speed = FX_Mul(speed, BOUNCE);
    }
    length = newLength;
    velocity = speed;
    offset.x = FX_Mul(newLength, FX_Cos(angle + DOWN));
    offset.y = FX_Mul(newLength, FX_Sin(angle + DOWN));
}

void ScuttlebugThread::rest()
{
}

static inline fx16 toThread(fx32 value) { return value >> 5; }

void ScuttlebugThread::drawStraight()
{
    G3_Begin(GX_BEGIN_QUADS);
    G3_Vtx(toThread(HALF_WIDTH), toThread(ABOVE_SCREEN), 0);
    G3_VtxXY(toThread(-HALF_WIDTH), toThread(ABOVE_SCREEN));
    G3_VtxXY(toThread(offset.x - HALF_WIDTH), toThread(offset.y));
    G3_VtxXY(toThread(offset.x + HALF_WIDTH), toThread(offset.y));
    G3_End();
}

void ScuttlebugThread::drawCurve()
{
    const Vec2* end = Curve::bendPoints(corners, corners + CORNER_COUNT, curve, PIECE_POINTS, FX32(1) / PIECE_POINTS);
    const Vec2* point = curve;
    G3_Begin(GX_BEGIN_QUAD_STRIP);
    fx32 right = point->x + HALF_WIDTH;
    fx16 top = toThread(point->y + ABOVE_SCREEN);
    G3_Vtx(toThread(right), top, 0);
    G3_VtxXY(toThread(right - 2 * HALF_WIDTH), top);
    do {
        right = point->x + HALF_WIDTH;
        fx16 y = toThread(point->y);
        point++;
        G3_VtxXY(toThread(right), y);
        G3_VtxXY(toThread(right - 2 * HALF_WIDTH), y);
    } while (point < end);
    G3_End();
}

// ov128
#include "Minigame/Trampoline.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"

namespace Minigame {

#define POINT_SCALE FX32(256)           // of the points' numbers in the 3D engine
#define TEXTURE_SIZE 0x400
#define PALETTE_SIZE 0x20
#define TEXTURE_PARAMS \
    (GX_TEXGEN_NORMAL | GX_TEXFMT_PLTT16 << 26 | 3 << 23 | 2 << 20 | 0x40000 | GX_TEXREPEAT_T | GX_TEXREPEAT_S)    // 32 x 64
#define CLOTH_LIGHT 1

#define LIFETIME 600
#define FLOOR_BOUNCES 3
#define SWING_SPEED 0x1400
#define SWING_FADE FX32(1.0 / 16)
#define VANISH_GROWTH FX32(1.0 / 32)

#define SUPER_BOUNCE_LIMIT FX32(1024)   // half the width times the distance from the middle
#define EDGE_PITCH (-310)
#define MIDDLE_PITCH 280
#define TURN_WIDTH FX32(8)              // how near to an end and
#define TURN_HEIGHT FX32(48)            // how far above it a jumper turns around

#define MIN_DRAWN_WIDTH 8
#define MIN_LENGTH FX32(48)
#define MIN_COSINE FX32(0.3421)         // of the slope: 70 degrees
#define CATCH_DEPTH FX32(36)            // jumpers that are that far below a new one still bounce

extern const u16 trampolinePalette[16];
extern const u8 trampolineTexture[TEXTURE_SIZE];

u32 Trampoline::textureAddress;
u32 Trampoline::paletteAddress;
TrampolineJumper* Trampoline::jumpers[TRAMPOLINE_JUMPERS];
Trampoline Trampoline::trampolines[TRAMPOLINE_COUNT];

static const u16 diffuseColors[FLOOR_BOUNCES] = { GX_RGB(31, 31, 31), GX_RGB(31, 31, 4), GX_RGB(31, 8, 0) };
static const u16 ambientColors[FLOOR_BOUNCES] = { GX_RGB(15, 15, 15), GX_RGB(12, 12, 0), GX_RGB(12, 12, 12) };

#define TEXCOORD(s, t) ((s) | (t) << 16)
static const u32 texCoords[TRAMPOLINE_POINTS][TRAMPOLINE_POINTS] = {
    { TEXCOORD(0, 0), TEXCOORD(341, 0), TEXCOORD(682, 0), TEXCOORD(1023, 0) },
    { TEXCOORD(0, 341), TEXCOORD(341, 341), TEXCOORD(682, 341), TEXCOORD(1023, 341) },
    { TEXCOORD(0, 682), TEXCOORD(341, 682), TEXCOORD(682, 682), TEXCOORD(1023, 682) },
    { TEXCOORD(0, 1023), TEXCOORD(341, 1023), TEXCOORD(682, 1023), TEXCOORD(1023, 1023) }
};

// The corners stay where they are.
static const fx32 swingWeights[TRAMPOLINE_POINTS][TRAMPOLINE_POINTS] = {
    { 0, FX32(6), FX32(6), 0 },
    { FX32(6), FX32(9), FX32(9), FX32(6) },
    { FX32(6), FX32(9), FX32(9), FX32(6) },
    { 0, FX32(6), FX32(6), 0 }
};

Trampoline::Trampoline()
{
    state = UNUSED;
}

Trampoline::~Trampoline()
{
}

void Trampoline::swing(const Vec3& position, const Vec3& velocity)
{
    fx32 speed = -VEC_DotProduct(&velocity, &normal);
    for (s32 row = 0; row < TRAMPOLINE_POINTS; row++) {
        for (s32 column = 0; column < TRAMPOLINE_POINTS; column++) {
            VecFx32 distance;
            VEC_Subtract(&restPoints[row][column], &position, &distance);
            fx32 nearness = FX_Div(halfWidth, halfWidth + VEC_Mag(&distance));
            swings[row][column] = FX_Mul(FX_Mul(speed, swingWeights[row][column]), nearness);
        }
    }
}

// The direction from the point before to the point after this one, distance being the number of points between neighbors.
static inline void getSlope(const VecFx32* point, s32 index, s32 distance, VecFx32& slope)
{
    if (index == 0)
        VEC_Subtract(point, point + distance, &slope);
    else if (index == TRAMPOLINE_POINTS - 1)
        VEC_Subtract(point - distance, point, &slope);
    else
        VEC_Subtract(point - distance, point + distance, &slope);
}

void Trampoline::updateNormals()
{
    const VecFx32* point = points[0];
    VecFx32* normal = normals[0];
    u32* packed = packedNormals[0];
    for (s32 row = 0; row < TRAMPOLINE_POINTS; row++) {
        for (s32 column = 0; column < TRAMPOLINE_POINTS; column++) {
            VecFx32 along;
            VecFx32 across;
            getSlope(point, column, 1, along);
            getSlope(point, row, TRAMPOLINE_POINTS, across);
            VEC_CrossProduct(&along, &across, normal);
            VEC_Normalize(normal, normal);
            // One would be too much for the 3D engine.
            normal->x = FX_Mul(normal->x, FX32(0.998046875));
            normal->y = FX_Mul(normal->y, FX32(0.998046875));
            normal->z = FX_Mul(normal->z, FX32(0.998046875));
            *packed = G3_PACK_NORMAL(normal->x, normal->y, normal->z);
            point++;
            normal++;
            packed++;
        }
    }
}

static inline void sendPoint(const VecFx32& point)
{
    G3_Vtx(point.x >> 8, point.y >> 8, point.z >> 8);
}

void Trampoline::draw()
{
    MtxFx43 cloth;
    MtxFx43 unscaled;
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX_Concat43(&Game::modelMatrix, &Game::viewMatrix, &unscaled);
    MTX::scale(Game::modelMatrix, scale.x, scale.y, scale.z);
    MTX_Concat43(&Game::modelMatrix, &Game::viewMatrix, &cloth);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_LoadMtx43(&unscaled);
    G3_MtxMode(GX_MTXMODE_POSITION);
    G3_LoadMtx43(&cloth);
    G3_Scale(POINT_SCALE, POINT_SCALE, POINT_SCALE);
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_TexImageParam(TEXTURE_PARAMS | textureAddress >> 3);
    G3_TexPlttBase(paletteAddress >> 4);
    G3_PolygonAttr(1 << CLOTH_LIGHT, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, number + 1, alpha, 0);
    G3_MaterialColorDiffAmb(diffuseColors[color], ambientColors[color], false);
    G3_MaterialColorSpecEmi(0, 0, true);
    // The lower side, with the normals turned around, then the upper one.
    for (s32 row = 0; row < TRAMPOLINE_POINTS - 1; row++) {
        G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
        for (s32 column = 0; column < TRAMPOLINE_POINTS; column++) {
            G3_DirectTexCoord(texCoords[row][column]);
            G3_DirectNormal(-packedNormals[row][column] & 0x3FFFFFFF);
            sendPoint(points[row][column]);
            G3_DirectTexCoord(texCoords[row + 1][column]);
            G3_DirectNormal(-packedNormals[row + 1][column] & 0x3FFFFFFF);
            sendPoint(points[row + 1][column]);
        }
        G3_End();
    }
    for (s32 row = 0; row < TRAMPOLINE_POINTS - 1; row++) {
        G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
        for (s32 column = 0; column < TRAMPOLINE_POINTS; column++) {
            G3_DirectTexCoord(texCoords[row + 1][column]);
            G3_DirectNormal(packedNormals[row + 1][column]);
            sendPoint(points[row + 1][column]);
            G3_DirectTexCoord(texCoords[row][column]);
            G3_DirectNormal(packedNormals[row][column]);
            sendPoint(points[row][column]);
        }
        G3_End();
    }
}

void Trampoline::update()
{
    (this->*updateState)();
}

void Trampoline::updateVanishing()
{
    if (Math::step<u8>(alpha, 0, 1)) {
        state = UNUSED;
        return;
    }
    scale.x += VANISH_GROWTH;
    scale.y += VANISH_GROWTH;
    scale.z += VANISH_GROWTH;
    updateNormals();
}

void Trampoline::vanish()
{
    updateState = &Trampoline::updateVanishing;
}

inline void Trampoline::applySwing()
{
    swingAngle += swingSpeed;
    fx32 height = -FX_Sin(swingAngle);
    fx32 x = FX_Mul(normal.x, height);
    fx32 y = FX_Mul(normal.y, height);
    for (s32 row = 0; row < TRAMPOLINE_POINTS; row++) {
        for (s32 column = 0; column < TRAMPOLINE_POINTS; column++) {
            points[row][column] = restPoints[row][column];
            points[row][column].x += FX_Mul(swings[row][column], x);
            points[row][column].y += FX_Mul(swings[row][column], y);
            Math::stepFx<fx32>(swings[row][column], 0, SWING_FADE);
        }
    }
    updateNormals();
}

void Trampoline::updateSwingingOut()
{
    if ((Math::frameCounter & 1) && Math::step<u8>(alpha, 0, 1))
        state = UNUSED;
    applySwing();
}

void Trampoline::swingOut()
{
    updateState = &Trampoline::updateSwingingOut;
}

void Trampoline::updateWaiting()
{
    bounceJumpers();
    applySwing();
    if (number != FLOOR_TRAMPOLINE && Math::step<s16>(timer, 0, 1))
        vanish();
}

void Trampoline::waitForJumper()
{
    updateState = &Trampoline::updateWaiting;
}

// On which side of the line a point is: -1, 0 or 1.
static inline s32 getSide(Vec2& line, const Vec2& toPoint)
{
    fx32 length = line.crossLength(toPoint);
    return length < -1 ? -1 : length > 1 ? 1 : length;
}

// The nearer to the middle, the higher.
static inline s32 getPitch(fx32 distance)
{
    return (EDGE_PITCH * distance + MIDDLE_PITCH * (FX32(1) - distance)) >> 12;
}

static inline void playBounce(s32 sfxID, s32 pitch, fx32 x)
{
    Sound::playSFX(sfxID, Sound::SET_PITCH | Sound::SET_PAN, 0, pitch, Sound::getPan(x + FX32(128)));
}

bool Trampoline::bounceJumpers()
{
    for (s32 i = 0; i < TRAMPOLINE_JUMPERS; i++) {
        if (jumpers[i] == NULL || !jumpers[i]->canBounce())
            continue;
        Vec3 now(*jumpers[i]->getPosition());
        Vec3 before(*jumpers[i]->getLastPosition());
        Vec3 step = Vec3::sub(now, before);
        now -= position;
        before -= position;
        fx32 along = VEC_DotProduct(&direction, &now);
        fx32 above = VEC_DotProduct(&normal, &now);
        fx32 lastAlong = VEC_DotProduct(&direction, &before);
        fx32 lastAbove = VEC_DotProduct(&normal, &before);
        VEC_DotProduct(&normal, &step);
        VEC_DotProduct(&direction, &step);
        Vec2 pointNow(along, above);
        Vec2 pointBefore(lastAlong, lastAbove);
        Vec2 left(-halfWidth, 0);
        Vec2 right(halfWidth, 0);

        // It hits the trampoline when it comes through it from above.
        Vec2 line = left.sub(right);
        Vec2 toFirst = left.sub(pointBefore);
        Vec2 toSecond = left.sub(pointNow);
        bool hit = false;
        s32 firstSide = getSide(line, toFirst);
        s32 secondSide = getSide(line, toSecond);
        if (firstSide * secondSide <= 0 && firstSide > secondSide) {
            line = pointBefore.sub(pointNow);
            toFirst = pointBefore.sub(left);
            toSecond = pointBefore.sub(right);
            firstSide = getSide(line, toFirst);
            secondSide = getSide(line, toSecond);
            if (firstSide * secondSide <= 0)
                hit = true;
        }
        if (hit) {
            hitPosition = now;
            hitVelocity = step;
            s32 pitch = getPitch(FX_Div(MATH_ABS(along), halfWidth));
            if (FX_Mul(MATH_ABS(along), halfWidth) < SUPER_BOUNCE_LIMIT) {
                jumpers[i]->contact = TrampolineJumper::SUPER_BOUNCE;
                playBounce(Sound::SFX_MGS_TRP_SUPER, pitch, position.x);
            } else {
                jumpers[i]->contact = TrampolineJumper::BOUNCE;
                playBounce(Sound::SFX_MGS_TRPOL1, pitch, position.x);
            }
            jumpers[i]->trampolineNormal = normal;
            jumpers[i]->trampolineOffset = along;
            jumpers[i]->trampolineHalfWidth = halfWidth;
            swingAngle = 0;
            swing(hitPosition, hitVelocity);
            if (--bouncesLeft == 0) {
                state = GOING;
                swingOut();
                return true;
            }
            color++;
            continue;
        }
        Vec3 fromLeftEnd = Vec3::add(now, Vec3::mul(direction, halfWidth));
        Vec3 fromRightEnd = Vec3::sub(now, Vec3::mul(direction, halfWidth));
        if (fromLeftEnd.y < 0 && fromLeftEnd.y > -TURN_HEIGHT) {
            if (fromLeftEnd.x > -TURN_WIDTH && fromLeftEnd.x < 0 && step.x > 0)
                jumpers[i]->contact = TrampolineJumper::TURN_AROUND;
        } else if (fromRightEnd.y < 0 && fromRightEnd.y > -TURN_HEIGHT) {
            if (fromRightEnd.x > 0 && fromRightEnd.x < TURN_WIDTH && step.x < 0)
                jumpers[i]->contact = TrampolineJumper::TURN_AROUND;
        }
    }
    return false;
}

// How far a point is from the middle for its row or column: the edges between the corners bend in.
static inline fx32 getStretch(s32 index)
{
    fx32 distance = index * FX32(1.0 / 16) - FX32(1.5 / 16);
    return FX32(1) - (FX32(1.5 / 16) - MATH_ABS(distance));
}

void Trampoline::setup(Vec2s& start, Vec2s& end)
{
    this->start = start;
    this->end = end;
    start.x -= 128;
    start.y = -start.y;
    end.x -= 128;
    end.y = -end.y;
    if (start.x > end.x) {
        Vec2s swapped = start;
        start = end;
        end = swapped;
    }
    Vec3 left(start.x << 12, start.y << 12, 0);
    Vec3 right(end.x << 12, end.y << 12, 0);
    position = Vec3::mul(Vec3::add(left, right), FX32(0.5));
    direction = Vec3::sub(right, left);
    direction.normalize();
    VecFx32 forward = { 0, 0, FX32(1) };
    normal = direction.cross(forward);
    if (normal.y < 0) {
        normal.x = -normal.x;
        normal.y = -normal.y;
    }
    hitPosition.x = 0;
    hitPosition.y = 0;
    hitPosition.z = 0;
    hitVelocity.x = -normal.x;
    hitVelocity.y = -normal.y;
    hitVelocity.z = -normal.z;
    hitVelocity *= FX32(0.5);
    left -= position;
    right -= position;

    // The cloth is as deep as it is wide.
    fx32 width = left.distance(right);
    fx32 rowDistance = width / (TRAMPOLINE_POINTS - 1);
    halfWidth = width >> 1;
    fx32 z = 0;
    for (s32 row = 0; row < TRAMPOLINE_POINTS; row++) {
        fx32 part = 0;
        for (s32 column = 0; column < TRAMPOLINE_POINTS; column++) {
            fx32 stretch = FX_Mul(getStretch(column), getStretch(row));
            VecFx32& point = points[row][column];
            point.x = FX_Mul(right.x, FX_Mul(part, stretch));
            point.x += FX_Mul(left.x, FX_Mul(FX32(1) - part, stretch));
            point.y = FX_Mul(right.y, FX_Mul(part, stretch));
            point.y += FX_Mul(left.y, FX_Mul(FX32(1) - part, stretch));
            point.z = z - halfWidth;
            point.z = FX_Mul(point.z, FX_Mul(stretch, stretch));
            restPoints[row][column] = point;
            part += FX32(1) / (TRAMPOLINE_POINTS - 1);
        }
        z += rowDistance;
    }
    swingAngle = 0;
    swingSpeed = SWING_SPEED;
    alpha = 31;
    swing(hitPosition, hitVelocity);
    updateNormals();
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);

    // The highest of the jumpers that are where the trampoline is now.
    TrampolineJumper* jumper = NULL;
    fx32 jumperAbove = 0;
    fx32 jumperAlong = 0;
    VecFx32 jumperPosition = { 0, 0, 0 };
    VecFx32 jumperVelocity = { 0, 0, 0 };
    for (s32 i = 0; i < TRAMPOLINE_JUMPERS; i++) {
        if (jumpers[i] == NULL || !jumpers[i]->canBounce())
            continue;
        Vec3 distance(*jumpers[i]->getPosition());
        Vec3 velocity(*jumpers[i]->getVelocity());
        distance -= position;
        fx32 along = VEC_DotProduct(&direction, &distance);
        fx32 above = VEC_DotProduct(&normal, &distance);
        fx32 rise = VEC_DotProduct(&normal, &velocity);
        VEC_DotProduct(&direction, &velocity);
        if (rise < FX32(1.0 / 16) && above <= jumperAbove && above > -CATCH_DEPTH && along > -halfWidth
            && along < halfWidth) {
            jumper = jumpers[i];
            jumperAbove = above;
            jumperAlong = along;
            jumperPosition = distance;
            jumperVelocity = velocity;
        }
    }
    if (jumper != NULL) {
        hitPosition.x = jumperPosition.x;
        hitPosition.y = jumperPosition.y;
        hitPosition.z = jumperPosition.z;
        hitVelocity.x = jumperVelocity.x;
        hitVelocity.y = jumperVelocity.y;
        hitVelocity.z = jumperVelocity.z;
        s32 pitch = getPitch(FX_Div(MATH_ABS(jumperAlong), halfWidth));
        if (FX_Mul(MATH_ABS(jumperAlong), halfWidth) < SUPER_BOUNCE_LIMIT) {
            jumper->contact = TrampolineJumper::SUPER_BOUNCE;
            playBounce(Sound::SFX_MGS_TRP_SUPER, pitch, position.x);
        } else {
            jumper->contact = TrampolineJumper::BOUNCE;
            playBounce(Sound::SFX_MGS_TRPOL1, pitch, position.x);
        }
        jumper->trampolineNormal = normal;
        jumper->trampolineOffset = jumperAlong;
        jumper->trampolineHalfWidth = halfWidth;
        state = GOING;
        swing(hitPosition, hitVelocity);
        swingOut();
        return;
    }
    timer = LIFETIME;
    state = IN_PLAY;
    waitForJumper();
}

void Trampoline::drawAll()
{
    NNS_G3dGeFlushBuffer();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_LoadMtx43(&Game::viewMatrix);
    Vec3 light(0, 0, -FX32(0.998046875));
    light.applyRotYZ(-0x2000);
    G3_LightVector(CLOTH_LIGHT, light.x, light.y, light.z);
    G3_LightColor(CLOTH_LIGHT, GX_COLOR_WHITE);
    for (s32 i = 0; i < TRAMPOLINE_COUNT; i++) {
        if (trampolines[i].state != UNUSED)
            trampolines[i].draw();
    }
}

void Trampoline::updateAll()
{
    for (s32 i = 0; i < TRAMPOLINE_COUNT; i++) {
        if (trampolines[i].state != UNUSED)
            trampolines[i].update();
    }
}

void Trampoline::removeAll()
{
    for (s32 i = 0; i < DRAWN_TRAMPOLINES; i++)
        trampolines[i].state = UNUSED;
}

void Trampoline::loadTexture()
{
    allocateTextureMemory(&textureAddress, TEXTURE_SIZE);
    paletteAddress = allocatePaletteMemory(PALETTE_SIZE, false);
    GX_BeginLoadTex();
    GX_LoadTex(trampolineTexture, textureAddress, TEXTURE_SIZE);
    GX_EndLoadTex();
    GX_BeginLoadTexPltt();
    GX_LoadTexPltt(trampolinePalette, paletteAddress, PALETTE_SIZE);
    GX_EndLoadTexPltt();
}

void Trampoline::placeFloor()
{
    Vec2s start = { 24, 176 };
    Vec2s end = { 232, 176 };
    trampolines[FLOOR_TRAMPOLINE].setup(start, end);
    trampolines[FLOOR_TRAMPOLINE].bouncesLeft = FLOOR_BOUNCES;
    trampolines[FLOOR_TRAMPOLINE].color = 0;
    trampolines[FLOOR_TRAMPOLINE].number = FLOOR_TRAMPOLINE;
}

static inline Vec2s difference(const Vec2s& a, const Vec2s& b)
{
    Vec2s result;
    subtract(&result, &a, &b);
    return result;
}

static inline s32 cross(const Vec2s& a, const Vec2s& b)
{
    return a.x * b.y - a.y * b.x;
}

static inline bool doLinesCross(const Vec2s& start, const Vec2s& end, const Vec2s& otherStart, const Vec2s& otherEnd)
{
    Vec2s line = difference(end, start);
    Vec2s toA = difference(otherStart, start);
    Vec2s toB = difference(otherEnd, start);
    if (cross(line, toA) * cross(line, toB) > 0)
        return false;                   // both are on the same side
    line = difference(otherEnd, otherStart);
    toA = difference(start, otherStart);
    toB = difference(end, otherStart);
    return cross(line, toA) * cross(line, toB) <= 0;
}

Trampoline* Trampoline::place(Vec2s& start, Vec2s& end)
{
    Vec2s line = difference(start, end);
    if ((s16)MATH_ABS(line.x) < MIN_DRAWN_WIDTH)
        return NULL;
    Vec2 drawn(line.x << 12, line.y << 12);
    Vec2 direction((line.x >> 1) << 12, (line.y >> 1) << 12);
    Vec2 middle(((start.x + end.x) >> 1) << 12, ((start.y + end.y) >> 1) << 12);
    if (!direction.normalizeSafe())
        return NULL;
    if (MATH_ABS(direction.x) < MIN_COSINE)
        return NULL;
    Vec2 flatter(direction.x, FX_Mul(direction.y, FX32(0.75)));
    if (drawn.length() < MIN_LENGTH) {
        direction *= FX_Div(MIN_LENGTH / 2, flatter.length());
        Vec2 newStart = middle.add(direction);
        Vec2 newEnd = middle.sub(direction);
        start.x = newStart.x >> 12;
        start.y = newStart.y >> 12;
        end.x = newEnd.x >> 12;
        end.y = newEnd.y >> 12;
    }
    for (s32 i = 0; i < DRAWN_TRAMPOLINES; i++) {
        if (trampolines[i].state != UNUSED)
            continue;
        for (s32 other = 0; other < TRAMPOLINE_COUNT; other++) {
            if (i == other || trampolines[other].state != IN_PLAY)
                continue;
            if (doLinesCross(start, end, trampolines[other].start, trampolines[other].end))
                return NULL;
        }
        Vec2s startCopy = start;
        Vec2s endCopy = end;
        trampolines[i].setup(startCopy, endCopy);
        trampolines[i].bouncesLeft = 1;
        trampolines[i].color = 0;
        trampolines[i].number = i;
        return &trampolines[i];
    }
    return NULL;
}

}

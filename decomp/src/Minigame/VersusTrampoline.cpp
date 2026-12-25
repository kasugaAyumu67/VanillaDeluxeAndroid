// ov129
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/SoundIDs.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusTrampoline.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"

namespace Minigame {

// 32 x 64 pixels, every second one the other way round from left to right.
#define TEXTURE_PARAMS \
    (GX_TEXGEN_NORMAL | GX_TEXFMT_PLTT16 << 26 | 3 << 23 | 2 << 20 | 0x40000 | GX_TEXREPEAT_T | GX_TEXREPEAT_S)
#define CLOTH_LIGHT 1
#define FULL_ALPHA 62                           // two for each step of the 3D engine
#define MAX_WIDTH FX32(128)
#define MIN_WIDTH FX32(48)
#define PLACED_FRAMES 600
#define SWING_SPEED 0x1400
#define MIDDLE_PITCH 280                        // the closer to the middle somebody hits it, the higher it sounds
#define END_PITCH -310

s32 VersusTrampoline::count;
s32 VersusTrampoline::uprightCount;
s32 VersusTrampoline::upsideDownCount;
u32 VersusTrampoline::textureAddress;
u32 VersusTrampoline::paletteAddress;
TrampolineJumper* VersusTrampoline::jumpers[VERSUS_TRAMPOLINE_JUMPERS];
VersusTrampoline* VersusTrampoline::trampolines[VERSUS_TRAMPOLINES];

extern const u16 versusTrampolinePalette[16];
extern const u8 versusTrampolineTexture[0x400];

// By how often somebody has jumped on it.
extern const u16 versusTrampolineDiffuse[3] = { 0x7FFF, 0x13FF, 0x011F };
extern const u16 versusTrampolineAmbient[3] = { 0x3DEF, 0x018C, 0x318C };

#define CLOTH_TEXCOORD(s, t) ((s) | (t) << 16)
#define CLOTH_TEXCOORDS(t) \
    { CLOTH_TEXCOORD(0, t), CLOTH_TEXCOORD(0x155, t), CLOTH_TEXCOORD(0x2AA, t), CLOTH_TEXCOORD(0x3FF, t) }

extern const u32 versusTrampolineTexCoords[VERSUS_TRAMPOLINE_POINTS][VERSUS_TRAMPOLINE_POINTS] = {
    CLOTH_TEXCOORDS(0),
    CLOTH_TEXCOORDS(0x155),
    CLOTH_TEXCOORDS(0x2AA),
    CLOTH_TEXCOORDS(0x3FF)
};

// How soft the cloth is: the corners are fixed.
extern const fx32 versusTrampolineSoftness[VERSUS_TRAMPOLINE_POINTS][VERSUS_TRAMPOLINE_POINTS] = {
    { 0, FX32(6), FX32(6), 0 },
    { FX32(6), FX32(9), FX32(9), FX32(6) },
    { FX32(6), FX32(9), FX32(9), FX32(6) },
    { 0, FX32(6), FX32(6), 0 }
};

static inline u32 packNormal(const VecFx32& normal)
{
    return (normal.x >> 3 & 0x3FF) | (normal.y >> 3 & 0x3FF) << 10 | (normal.z >> 3 & 0x3FF) << 20;
}

void VersusTrampoline::swing(const Vec3& hitPosition, const Vec3& hitVelocity)
{
    fx32 force = -VEC_DotProduct(&hitVelocity, &normal);
    for (s32 i = 0; i < VERSUS_TRAMPOLINE_POINTS; i++) {
        for (s32 j = 0; j < VERSUS_TRAMPOLINE_POINTS; j++) {
            VecFx32 way;
            VEC_Subtract(&restPoints[i][j], &hitPosition, &way);
            fx32 nearness = FX_Div(halfWidth, halfWidth + VEC_Mag(&way));
            swings[i][j] = FX_Mul(FX_Mul(force, versusTrampolineSoftness[i][j]), nearness);
        }
    }
}

void VersusTrampoline::updateNormals()
{
    enum { LAST = VERSUS_TRAMPOLINE_POINTS - 1 };
    for (s32 i = 0; i < VERSUS_TRAMPOLINE_POINTS; i++) {
        for (s32 j = 0; j < VERSUS_TRAMPOLINE_POINTS; j++) {
            VecFx32 along = { 0, 0, 0 };
            VecFx32 across = { 0, 0, 0 };
            VEC_Subtract(&points[i][j == 0 ? 0 : j - 1], &points[i][j == LAST ? LAST : j + 1], &along);
            VEC_Subtract(&points[i == 0 ? 0 : i - 1][j], &points[i == LAST ? LAST : i + 1][j], &across);
            VecFx32& pointNormal = normals[i][j];
            VEC_CrossProduct(&along, &across, &pointNormal);
            VEC_Normalize(&pointNormal, &pointNormal);
            // The 3D engine's numbers end just below 1.
            pointNormal.x = FX_Mul(pointNormal.x, 0xFF8);
            pointNormal.y = FX_Mul(pointNormal.y, 0xFF8);
            pointNormal.z = FX_Mul(pointNormal.z, 0xFF8);
            packedNormals[i][j] = packNormal(pointNormal);
        }
    }
}

static inline void sendVertex(u32 texCoord, u32 packedNormal, const VecFx32& point)
{
    G3_DirectTexCoord(texCoord);
    G3_COMMAND(0x04000484) = packedNormal;
    G3_Vtx(point.x >> 8, point.y >> 8, point.z >> 8);       // the matrix makes them 256 times as large
}

void VersusTrampoline::draw()
{
    MtxFx43 vectorMatrix;
    MtxFx43 positionMatrix;
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX_Concat43(&Game::modelMatrix, &Game::viewMatrix, &vectorMatrix);
    MTX::scale(Game::modelMatrix, scale.x, scale.y, scale.z);
    MTX_Concat43(&Game::modelMatrix, &Game::viewMatrix, &positionMatrix);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_LoadMtx43(&vectorMatrix);
    G3_MtxMode(GX_MTXMODE_POSITION);                        // the scale isn't for the normals
    G3_LoadMtx43(&positionMatrix);
    G3_Scale(FX32(256), FX32(256), FX32(256));
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_TexImageParam(TEXTURE_PARAMS | textureAddress >> 3);
    G3_TexPlttBase(paletteAddress >> 4);
    G3_PolygonAttr(1 << CLOTH_LIGHT, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, number + 1, (u8)(alpha >> 1), 0);
    G3_MaterialColorDiffAmb(versusTrampolineDiffuse[color], versusTrampolineAmbient[color], false);
    G3_MaterialColorSpecEmi(0, 0, true);

    // The lower side, then the upper one.
    for (s32 i = 0; i < VERSUS_TRAMPOLINE_POINTS - 1; i++) {
        G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
        for (s32 j = 0; j < VERSUS_TRAMPOLINE_POINTS; j++) {
            sendVertex(versusTrampolineTexCoords[i][j], -packedNormals[i][j] & 0x3FFFFFFF, points[i][j]);
            sendVertex(versusTrampolineTexCoords[i + 1][j], -packedNormals[i + 1][j] & 0x3FFFFFFF, points[i + 1][j]);
        }
        G3_End();
    }
    for (s32 i = 0; i < VERSUS_TRAMPOLINE_POINTS - 1; i++) {
        G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
        for (s32 j = 0; j < VERSUS_TRAMPOLINE_POINTS; j++) {
            sendVertex(versusTrampolineTexCoords[i + 1][j], packedNormals[i + 1][j], points[i + 1][j]);
            sendVertex(versusTrampolineTexCoords[i][j], packedNormals[i][j], points[i][j]);
        }
        G3_End();
    }
}

void VersusTrampoline::update()
{
    (this->*updateState)();
}

inline void VersusTrampoline::free()
{
    if (side != UPRIGHT)
        upsideDownCount--;
    else
        uprightCount--;
    state = UNUSED;
}

void VersusTrampoline::updateVanishing()
{
    if (Math::step<u8>(alpha, 1, 2)) {
        free();
        return;
    }
    scale.x += FX32(0.03125);
    scale.y += FX32(0.03125);
    scale.z += FX32(0.03125);
    updateNormals();
}

void VersusTrampoline::vanish()
{
    updateState = &VersusTrampoline::updateVanishing;
}

// A trampoline from a long line is larger than its size at first.
inline void VersusTrampoline::growBack()
{
    Math::stepFx<fx32>(scale.x, FX32(1), FX32(0.0625));
    Math::stepFx<fx32>(scale.y, FX32(1), FX32(0.0625));
    Math::stepFx<fx32>(scale.z, FX32(1), FX32(0.0625));
}

inline void VersusTrampoline::applySwing()
{
    swingAngle += swingSpeed;
    fx32 swing = -FX_Sin(swingAngle);
    fx32 x = FX_Mul(normal.x, swing);
    fx32 y = FX_Mul(normal.y, swing);
    for (s32 i = 0; i < VERSUS_TRAMPOLINE_POINTS; i++) {
        for (s32 j = 0; j < VERSUS_TRAMPOLINE_POINTS; j++) {
            VecFx32& point = points[i][j];
            point = restPoints[i][j];
            point.x += FX_Mul(swings[i][j], x);
            point.y += FX_Mul(swings[i][j], y);
            Math::stepFx<fx32>(swings[i][j], 0, FX32(0.0625));
        }
    }
    updateNormals();
}

void VersusTrampoline::updateSwingingOut()
{
    growBack();
    if (Math::step<u8>(alpha, 1, 1))
        free();
    applySwing();
}

void VersusTrampoline::swingOut()
{
    updateState = &VersusTrampoline::updateSwingingOut;
}

void VersusTrampoline::updateWaiting()
{
    growBack();
    bounceJumpers();
    applySwing();
    if (Math::step<s16>(timer, 0, 1))
        vanish();
}

void VersusTrampoline::waitForJumper()
{
    updateState = &VersusTrampoline::updateWaiting;
}

static inline s32 getSign(fx32 value)
{
    return value < -1 ? -1 : value > 1 ? 1 : value;
}

// The jumper has been hit at offset from the middle.
inline void VersusTrampoline::play(TrampolineJumper* jumper, fx32 offset)
{
    fx32 distance = FX_Div(MATH_ABS(offset), halfWidth);
    s32 pitch = (END_PITCH * distance + MIDDLE_PITCH * (FX32(1) - distance)) >> 12;
    if (FX_Mul(MATH_ABS(offset), halfWidth) < FX32(1024)) {
        jumper->contact = TrampolineJumper::SUPER_BOUNCE;
        VersusSound::playSFX3D(Sound::SFX_MGS_TRP_SUPER, position.x, pitch);
    } else {
        jumper->contact = TrampolineJumper::BOUNCE;
        VersusSound::playSFX3D(Sound::SFX_MGS_TRPOL1, position.x, pitch);
    }
}

bool VersusTrampoline::bounceJumpers()
{
    for (s32 i = 0; i < VERSUS_TRAMPOLINE_JUMPERS; i++) {
        if (jumpers[i] == NULL || !jumpers[i]->canBounce())
            continue;
        Vec3 place = *jumpers[i]->getPosition();
        Vec3 lastPlace = *jumpers[i]->getLastPosition();
        Vec3 step = Vec3::sub(place, lastPlace);
        place -= position;
        lastPlace -= position;
        fx32 offset = VEC_DotProduct(&direction, &place);
        fx32 height = VEC_DotProduct(&normal, &place);
        fx32 lastOffset = VEC_DotProduct(&direction, &lastPlace);
        fx32 lastHeight = VEC_DotProduct(&normal, &lastPlace);
        VEC_DotProduct(&normal, &step);
        VEC_DotProduct(&direction, &step);

        // Seen from the trampoline: whether the jumper's last step goes through it from above.
        Vec2 from(lastOffset, lastHeight);
        Vec2 to(offset, height);
        Vec2 left(-halfWidth, 0);
        Vec2 right(halfWidth, 0);
        Vec2 line = left.sub(right);
        Vec2 toFirst = left.sub(from);
        Vec2 toSecond = left.sub(to);
        bool hit = false;
        s32 firstSide = getSign(line.crossLength(toFirst));
        s32 secondSide = getSign(line.crossLength(toSecond));
        if (firstSide * secondSide <= 0 && firstSide > secondSide) {
            line = from.sub(to);
            toFirst = from.sub(left);
            toSecond = from.sub(right);
            firstSide = getSign(line.crossLength(toFirst));
            secondSide = getSign(line.crossLength(toSecond));
            if (firstSide * secondSide <= 0)
                hit = true;
        }

        if (hit) {
            hitPosition = place;
            hitVelocity = step;
            play(jumpers[i], offset);
            jumpers[i]->trampolineNormal = normal;
            jumpers[i]->trampolineOffset = offset;
            jumpers[i]->trampolineHalfWidth = halfWidth;
            swingAngle = 0;
            swing(hitPosition, hitVelocity);
            if (--bouncesLeft == 0) {
                state = GOING;
                swingOut();
                return true;
            }
            color++;
        } else if (side != UPRIGHT) {
            // Bumping into one of the ends from outside turns the jumper around.
            Vec3 fromLeft = Vec3::add(place, Vec3::mul(direction, halfWidth));
            Vec3 fromRight = Vec3::sub(place, Vec3::mul(direction, halfWidth));
            if (fromLeft.y < FX32(48) && fromLeft.y > 0) {
                if (fromLeft.x > FX32(-8) && fromLeft.x < 0 && step.x > 0)
                    jumpers[i]->contact = TrampolineJumper::TURN_AROUND;
            } else if (fromRight.y < FX32(48) && fromRight.y > 0) {
                if (fromRight.x > 0 && fromRight.x < FX32(8) && step.x < 0)
                    jumpers[i]->contact = TrampolineJumper::TURN_AROUND;
            }
        } else {
            Vec3 fromLeft = Vec3::add(place, Vec3::mul(direction, halfWidth));
            Vec3 fromRight = Vec3::sub(place, Vec3::mul(direction, halfWidth));
            if (fromLeft.y < 0 && fromLeft.y > FX32(-48)) {
                if (fromLeft.x > FX32(-8) && fromLeft.x < 0 && step.x > 0)
                    jumpers[i]->contact = TrampolineJumper::TURN_AROUND;
            } else if (fromRight.y < 0 && fromRight.y > FX32(-48)) {
                if (fromRight.x > 0 && fromRight.x < FX32(8) && step.x < 0)
                    jumpers[i]->contact = TrampolineJumper::TURN_AROUND;
            }
        }
    }
    return false;
}

void VersusTrampoline::setup(Vec2s* from, Vec2s* to, s32 newSide)
{
    start = *from;
    end = *to;
    from->x = from->x - 128;
    from->y = -from->y;
    to->x = to->x - 128;
    to->y = -to->y;
    if (from->x > to->x) {
        Vec2s swapped = *from;
        *from = *to;
        *to = swapped;
    }
    Vec3 left(from->x << 12, from->y << 12, 0);
    Vec3 right(to->x << 12, to->y << 12, 0);
    position = Vec3::mul(Vec3::add(left, right), FX32(0.5));
    direction = Vec3::sub(right, left);
    direction.normalize();
    normal = direction.cross(Vec3(0, 0, FX32(1)));
    if ((normal.y < 0 && newSide == UPRIGHT) || (normal.y > 0 && newSide != UPRIGHT)) {
        normal.x = -normal.x;
        normal.y = -normal.y;
    }
    hitPosition = Vec3(0, 0, 0);
    hitVelocity = Vec3(-normal.x, -normal.y, -normal.z);
    hitVelocity *= FX32(0.5);
    left -= position;
    right -= position;

    fx32 width = left.distance(right);
    fx32 firstScale = FX32(1);
    if (width > MAX_WIDTH) {
        firstScale = FX_Div(width, MAX_WIDTH);
        fx32 factor = FX_Inv(firstScale);
        left.x = FX_Mul(left.x, factor);
        left.y = FX_Mul(left.y, factor);
        right.x = FX_Mul(right.x, factor);
        right.y = FX_Mul(right.y, factor);
        width = MAX_WIDTH;
    }
    fx32 depth = width / 3;
    halfWidth = width >> 1;

    // A square that is a bit narrower between its corners.
    for (s32 i = 0; i < VERSUS_TRAMPOLINE_POINTS; i++) {
        fx32 fromMiddle = i * FX32(0.0625) - FX32(0.09375);
        for (s32 j = 0; j < VERSUS_TRAMPOLINE_POINTS; j++) {
            fx32 fromMiddleAlong = j * FX32(0.0625) - FX32(0.09375);
            fx32 size = FX_Mul(FX32(1) - (FX32(0.09375) - MATH_ABS(fromMiddleAlong)),
                               FX32(1) - (FX32(0.09375) - MATH_ABS(fromMiddle)));
            fx32 place = j * 0x555;                         // 0 to 1
            fx32 rightPart = FX_Mul(place, size);
            fx32 leftPart = FX_Mul(FX32(1) - place, size);
            VecFx32& point = points[i][j];
            point.x = FX_Mul(right.x, rightPart) + FX_Mul(left.x, leftPart);
            point.y = FX_Mul(right.y, rightPart) + FX_Mul(left.y, leftPart);
            point.z = FX_Mul(i * depth - halfWidth, FX_Mul(size, size));
            restPoints[i][j] = point;
        }
    }

    swingAngle = 0;
    swingSpeed = SWING_SPEED;
    alpha = FULL_ALPHA;
    swing(hitPosition, hitVelocity);
    updateNormals();
    scale.x = scale.y = scale.z = firstScale;

    // It can be drawn right below somebody who falls.
    TrampolineJumper* lowest = NULL;
    fx32 lowestHeight = 0;
    fx32 lowestOffset = 0;
    Vec3 lowestPlace(0, 0, 0);
    Vec3 lowestVelocity(0, 0, 0);
    for (s32 i = 0; i < VERSUS_TRAMPOLINE_JUMPERS; i++) {
        if (jumpers[i] == NULL || !jumpers[i]->canBounce())
            continue;
        Vec3 place = *jumpers[i]->getPosition();
        Vec3 velocity = *jumpers[i]->getVelocity();
        place -= position;
        fx32 offset = VEC_DotProduct(&direction, &place);
        fx32 height = VEC_DotProduct(&normal, &place);
        fx32 speed = VEC_DotProduct(&normal, &velocity);
        VEC_DotProduct(&direction, &velocity);
        if (speed < FX32(0.0625) && height <= lowestHeight && height > FX32(-36) && offset > -halfWidth &&
            offset < halfWidth) {
            lowestPlace = place;
            lowest = jumpers[i];
            lowestHeight = height;
            lowestOffset = offset;
            lowestVelocity = velocity;
        }
    }
    if (lowest != NULL) {
        hitPosition = lowestPlace;
        hitVelocity = lowestVelocity;
        play(lowest, lowestOffset);
        lowest->trampolineNormal = normal;
        lowest->trampolineOffset = lowestOffset;
        lowest->trampolineHalfWidth = halfWidth;
        state = GOING;
        swing(hitPosition, hitVelocity);
        swingOut();
    } else {
        timer = PLACED_FRAMES;
        state = IN_PLAY;
        waitForJumper();
    }
}

void VersusTrampoline::drawAll()
{
    NNS_G3dGeFlushBuffer();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_LoadMtx43(&Game::viewMatrix);
    Vec3 light(0, 0, -0xFF8);
    light.applyRotYZ(-0x2000);
    G3_LightVector(CLOTH_LIGHT, light.x, light.y, light.z);
    G3_LightColor(CLOTH_LIGHT, GX_COLOR_WHITE);
    for (s32 i = 0; i < count; i++) {
        if (trampolines[i]->state != UNUSED && trampolines[i]->side == UPRIGHT)
            trampolines[i]->draw();
    }
    G3_LightVector(CLOTH_LIGHT, light.x, -light.y, light.z);
    for (s32 i = 0; i < count; i++) {
        if (trampolines[i]->state != UNUSED && trampolines[i]->side != UPRIGHT)
            trampolines[i]->draw();
    }
}

void VersusTrampoline::updateAll()
{
    for (s32 i = 0; i < count; i++) {
        if (trampolines[i]->state != UNUSED)
            trampolines[i]->update();
    }
}

void VersusTrampoline::removeAll()
{
    for (s32 i = 0; i < count; i++)
        trampolines[i]->state = UNUSED;
    uprightCount = 0;
    upsideDownCount = 0;
}

void VersusTrampoline::init(VersusTrampoline* newTrampolines, s32 newCount)
{
    for (s32 i = 0; i < newCount; i++)
        trampolines[i] = &newTrampolines[i];
    count = newCount;
    allocateTextureMemory(&textureAddress, sizeof(versusTrampolineTexture));
    paletteAddress = allocatePaletteMemory(sizeof(versusTrampolinePalette), false);
    GX_BeginLoadTex();
    GX_LoadTex(versusTrampolineTexture, textureAddress, sizeof(versusTrampolineTexture));
    GX_EndLoadTex();
    GX_BeginLoadTexPltt();
    GX_LoadTexPltt(versusTrampolinePalette, paletteAddress, sizeof(versusTrampolinePalette));
    GX_EndLoadTexPltt();
}

static inline s32 cross(const Vec2s& a, const Vec2s& b)
{
    return a.x * b.y - a.y * b.x;
}

// Whether the points a and b are on different sides of a line through from.
static inline bool isBetween(const Vec2s& line, const Vec2s& a, const Vec2s& b)
{
    return cross(line, a) * cross(line, b) <= 0;
}

VersusTrampoline* VersusTrampoline::place(Vec2s* from, Vec2s* to, s32 newSide)
{
    if (newSide != UPRIGHT && upsideDownCount >= MAX_TRAMPOLINES_PER_SIDE)
        return NULL;
    if (newSide == UPRIGHT && uprightCount >= MAX_TRAMPOLINES_PER_SIDE)
        return NULL;
    Vec2s line;
    subtract(&line, from, to);
    if ((s16)MATH_ABS(line.x) < 8)
        return NULL;
    Vec2 length(line.x << 12, line.y << 12);
    Vec2 half(line.x >> 1 << 12, line.y >> 1 << 12);
    Vec2 middle((from->x + to->x) >> 1 << 12, (from->y + to->y) >> 1 << 12);
    if (!half.normalizeSafe())
        return NULL;
    if (MATH_ABS(half.x) < 0x579)               // steeper than 70 degrees
        return NULL;
    if (length.length() < MIN_WIDTH) {
        Vec2 flattened(half.x, FX_Mul(half.y, FX32(0.75)));
        half *= FX_Div(MIN_WIDTH / 2, flattened.length());
        Vec2 newFrom = middle.add(half);
        Vec2 newTo = middle.sub(half);
        from->x = newFrom.x >> 12;
        from->y = newFrom.y >> 12;
        to->x = newTo.x >> 12;
        to->y = newTo.y >> 12;
    }

    for (s32 i = 0; i < count; i++) {
        if (trampolines[i]->state != UNUSED)
            continue;
        for (s32 j = 0; j < count; j++) {
            if (i == j || trampolines[j]->state == UNUSED || newSide != trampolines[j]->side ||
                trampolines[j]->state != IN_PLAY)
                continue;
            Vec2s toFirst;
            Vec2s toSecond;
            subtract(&line, to, from);
            subtract(&toFirst, &trampolines[j]->start, from);
            subtract(&toSecond, &trampolines[j]->end, from);
            if (!isBetween(line, toFirst, toSecond))
                continue;
            subtract(&line, &trampolines[j]->end, &trampolines[j]->start);
            subtract(&toFirst, from, &trampolines[j]->start);
            subtract(&toSecond, to, &trampolines[j]->start);
            if (isBetween(line, toFirst, toSecond))
                return NULL;
        }
        Vec2s newStart = *from;
        Vec2s newEnd = *to;
        trampolines[i]->setup(&newStart, &newEnd, newSide);
        trampolines[i]->bouncesLeft = 1;
        trampolines[i]->color = 0;
        trampolines[i]->number = i;
        trampolines[i]->side = newSide;
        if (newSide != UPRIGHT)
            upsideDownCount++;
        else
            uprightCount++;
        return trampolines[i];
    }
    return NULL;
}

}

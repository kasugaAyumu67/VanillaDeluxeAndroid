// ov054
#include "Graphics/CurveStrip.hpp"
#include "Game/Game.hpp"
#include "Graphics/TextureHelper.hpp"
#include "Math/Curve.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "System/Cache.hpp"

#define FILE_VINE_TEXTURES 0x609

#define CURVE_STEP (FX32(1) / 8)
#define LEAST_CURVE FX32(0.0625)        // shorter ones have all their points at the same place of the texture
#define TO_THE_SIDE 0x4000

#define VINE_HALF_WIDTH 16
#define VINE_TEXTURE_WIDTH FX32(64)
#define VINE_END_LENGTH FX32(32)

const fx32 VineStrip::partTextureY[PART_COUNT] = { 0, FX32(-16), FX32(-16) };

static inline fx16 toVertex(fx32 value) { return value >> 6; }

static inline s16 halfwayAngle(s32 from, s32 to) { return from + (s16)(((s16)(to - from) >> 1) + TO_THE_SIDE); }

// The vector across a strip that goes in a direction.
static inline Vec2 getSide(s16 angle, s32 halfWidth)
{
    return Vec2(FX_Cos(angle) * halfWidth, FX_Sin(angle) * halfWidth);
}

static inline void beginStrip(const Vec3& position)
{
    Vec3 place = position;
    place.x += FX32(0.5);
    TextureHelper::beginRender(place, TextureHelper::vertexScale);
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Translate(FX32(-8), FX32(-8), 0);                        // half a texel
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
}

void CurveStrip::drawPoints(const Vec3& position, CurvePoint* points, const CurvePoint* end)
{
    Vec2 difference;
    CurvePoint* next = points + 1;
    for (; next < end; next++) {
        if (isApart(*points, *next, difference))
            break;
    }
    if (next == end)
        return;
    beginStrip(position);
    TextureHelper::bindTexture(info);
    s8 half = halfWidth;
    fx32 width = textureWidth;
    G3_Begin(primitive);

    // Each point has an edge across the strip, halfway between the directions before and after it.
    s32 angle = FX_Atan2Idx(difference.y, difference.x);
    {
        Vec2 side = getSide(angle + TO_THE_SIDE, half);
        Vec2 corner = points->position.add(side);
        G3_TexCoord(points->place, 0);
        G3_Vtx(toVertex(corner.x), toVertex(corner.y), 0);
        Vec2 otherCorner = points->position.sub(side);
        G3_TexCoord(points->place, width);
        G3_VtxXY(toVertex(otherCorner.x), toVertex(otherCorner.y));
    }
    CurvePoint* point = next;
    for (next++; next < end; next++) {
        if (!isApart(*point, *next, difference))
            continue;
        s32 nextAngle = FX_Atan2Idx(difference.y, difference.x);
        Vec2 side = getSide(halfwayAngle(angle, nextAngle), half);
        Vec2 corner = point->position.add(side);
        G3_TexCoord(point->place, 0);
        G3_VtxXY(toVertex(corner.x), toVertex(corner.y));
        Vec2 otherCorner = point->position.sub(side);
        G3_TexCoord(point->place, width);
        G3_VtxXY(toVertex(otherCorner.x), toVertex(otherCorner.y));
        angle = nextAngle;
        point = next;
    }
    Vec2 side = getSide(angle + TO_THE_SIDE, half);
    Vec2 corner = point->position.add(side);
    G3_TexCoord(point->place, 0);
    G3_VtxXY(toVertex(corner.x), toVertex(corner.y));
    Vec2 otherCorner = point->position.sub(side);
    G3_TexCoord(point->place, width);
    G3_VtxXY(toVertex(otherCorner.x), toVertex(otherCorner.y));
    G3_End();
}

void CurveStrip::setup(s8 newHalfWidth, fx32 newTextureWidth, u32 textureParams, u32 newPrimitive)
{
    textureWidth = newTextureWidth;
    halfWidth = newHalfWidth;
    primitive = newPrimitive;
    TextureHelper::setupTexture(texture, info, textureParams | GX_TEXGEN_TEXCOORD, 0, 0);
}

// Half pixels, rounded: not 0 when there is any.
static inline s32 getHalfPixels(Vec2& distance)
{
    distance.x += 0x80;
    distance.y += 0x80;
    distance.x >>= 8;
    distance.y >>= 8;
    return distance.x | distance.y;
}

s32 CurveStrip::isApart(const CurvePoint& a, CurvePoint& b, Vec2& difference)
{
    Vec2 distance = b.position.sub(a.position);
    difference.x = distance.x;
    difference.y = distance.y;
    return getHalfPixels(distance);
}

bool CurveStrip::load(u32 fileID)
{
    return texture.load(FS::Cache::getFile(fileID));
}

bool CurveStrip::loadFile(u32 fileID)
{
    FS::Cache::loadFile(fileID, false);
    return true;
}

void CurveStrip::draw(const Vec3& position, const Vec2* corners, const Vec2* cornersEnd, const fx32* lengths,
                      CurvePoint* points, fx32 start)
{
    drawPoints(position, points, makePoints(corners, cornersEnd, lengths, points, start));
}

CurvePoint* CurveStrip::makePoints(const Vec2* corners, const Vec2* cornersEnd, const fx32* lengths, CurvePoint* points,
                                   fx32 start)
{
    const Vec2* point;
    fx32 corner = start - (lengths[0] >> 1);
    fx32 place = start;
    do {
        const Vec2* curveEnd = Curve::bendPoints(corners, corners + 3, curve, PIECE_POINTS, CURVE_STEP);
        fx32 textureLength = (lengths[0] >> 1) + (lengths[1] >> 1);
        fx32 length = 0;
        fx32* curveLength = curveLengths;
        for (point = curve; point + 1 < curveEnd; point++) {
            length += point->distance(point[1]);
            *curveLength++ = length;
        }

        point = curve;
        if (length < LEAST_CURVE) {
            do {
                points->position.x = point->x;
                points->position.y = point->y;
                points->place = place;
                point++;
                points++;
            } while (point < curveEnd - 1);
        }
        else {
            curveLength = curveLengths;
            points->position.x = point->x;
            points->position.y = point->y;
            points->place = place;
            point++;
            points++;
            do {
                points->position.x = point->x;
                points->position.y = point->y;
                points->place = FX_MulFx64c(textureLength, FX_DivFx64c(*curveLength, length)) + place;
                point++;
                curveLength++;
                points++;
            } while (point < curveEnd - 1);
        }
        corner += lengths[0];
        corners++;
        place = corner + (lengths[1] >> 1);
        lengths++;
    } while (corners < cornersEnd - 2);
    points->position.x = point->x;
    points->position.y = point->y;
    points->place = place;
    return points + 1;
}

void VineStrip::draw(const Vec3& position, const Vec2* corners, const Vec2* cornersEnd, const fx32* lengths, VinePoint* points,
                     fx32 length)
{
    drawPoints(position, points, splitParts(points, makePoints(corners, cornersEnd, lengths, points), length));
}

// Every part begins with a point of its own.
VinePoint* VineStrip::splitParts(VinePoint* points, VinePoint* end, fx32 length)
{
    const struct { fx32 end; u8 part; } parts[2] = {
        { VINE_END_LENGTH, PART_START },
        { length * 2 - VINE_END_LENGTH, PART_MIDDLE }
    };
    VinePoint* point = points;
    for (s32 i = 0; i < 2; i++) {
        fx32 partEnd = parts[i].end;
        if (point->place >= partEnd)
            continue;
        const VinePoint* last = end - 1;
        for (;;) {
            point->part = parts[i].part;
            fx32 nextPlace = point[1].place;
            if (nextPlace == partEnd) {
                point++;
                break;
            }
            if (nextPlace > partEnd) {
                Vec2 cut(point[1].position.x, point[1].position.y);
                cut -= point->position;
                cut.x = FX_Mul(cut.x, partEnd - point->place);
                cut.x = FX_Div(cut.x, nextPlace - point->place);
                cut.y = FX_Mul(cut.y, partEnd - point->place);
                cut.y = FX_Div(cut.y, nextPlace - point->place);
                cut.x += point->position.x;
                cut.y += point->position.y;
                if (!isApart(cut, point[1].position)) {
                    point++;
                }
                else if (isApart(cut, point->position)) {
                    point++;
                    makeRoom(point, end);
                    end++;
                    point->position.x = cut.x;
                    point->position.y = cut.y;
                }
                point->place = partEnd;
                break;
            }
            point++;
            if (point == last) {
                point->part = parts[i].part;
                return end;
            }
        }
    }
    do {
        point->part = PART_END;
        point++;
    } while (point < end);
    return end;
}

void VineStrip::makeRoom(VinePoint* point, VinePoint* end)
{
    while (end > point) {
        end--;
        end[1].position.x = end->position.x;
        end[1].position.y = end->position.y;
        end[1].place = end->place;
        end[1].part = end->part;
    }
}

VinePoint* VineStrip::makePoints(const Vec2* corners, const Vec2* cornersEnd, const fx32* lengths, VinePoint* points)
{
    const Vec2* point;
    VinePoint* last = NULL;
    fx32 corner = -lengths[0];
    fx32 place = 0;
    do {
        const Vec2* curveEnd = Curve::bendPoints(corners, corners + 3, curve, PIECE_POINTS, CURVE_STEP);
        fx32 textureLength = lengths[0] + lengths[1];
        fx32 length = 0;
        fx32* curveLength = curveLengths;
        for (point = curve; point + 1 < curveEnd; point++) {
            length += point->distance(point[1]);
            *curveLength++ = length;
        }

        point = curve;
        if (length < LEAST_CURVE) {
            do {
                points = addPoint(points, *point, &last, place);
                point++;
            } while (point < curveEnd - 1);
        }
        else {
            curveLength = curveLengths;
            points = addPoint(points, *point, &last, place);
            point++;
            do {
                fx32 distance = FX_MulFx64c(textureLength, FX_DivFx64c(*curveLength, length));
                points = addPoint(points, *point, &last, distance + place);
                point++;
                curveLength++;
            } while (point < curveEnd - 1);
        }
        corner += lengths[0] * 2;
        corners++;
        place = corner + lengths[1];
        lengths++;
    } while (corners < cornersEnd - 2);
    return addPoint(points, *point, &last, place);
}

VinePoint* VineStrip::addPoint(VinePoint* point, const Vec2& position, VinePoint** last, fx32 place)
{
    if (*last == NULL || isApart(position, (*last)->position)) {
        point->position.x = position.x;
        point->position.y = position.y;
        point->place = place;
        *last = point;
        point++;
    }
    return point;
}

s32 VineStrip::isApart(const Vec2& a, Vec2& b)
{
    Vec2 distance = b.sub(a);
    return getHalfPixels(distance);
}

void HangingRopeStrip::draw(const Vec3& position, s32 nodeCount)
{
    makeLengths(nodeCount);
    const Vec2* cornersEnd = makeCorners(nodeCount);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    strip.draw(position, corners, cornersEnd, lengths, points, 0);
}

void HangingRopeStrip::setup(s8 halfWidth, fx32 textureWidth)
{
    MI_CpuClear32(nodes, sizeof(nodes));
    MI_CpuClear32(nodeLengths, sizeof(nodeLengths));
    strip.setup(halfWidth, textureWidth, GX_TEXREPEAT_S, GX_BEGIN_TRIANGLE_STRIP);
}

// The first node twice, so that the curve begins there, and at the end one that is as far behind the last one.
static inline Vec2* putCorners(Vec2* corner, Vec2* node, s32 nodeCount)
{
    corner->x = node->x;
    corner->y = node->y;
    corner++;
    const Vec2* last = corner + nodeCount - 1;
    do {
        corner->x = node->x;
        corner->y = node->y;
        corner++;
        node++;
    } while (corner < last);
    Vec2 beyond = node->sub(node[-1]);
    beyond.x <<= 1;
    beyond.y <<= 1;
    beyond = beyond.add(node[-1]);
    corner->x = beyond.x;
    corner->y = beyond.y;
    return corner + 1;
}

Vec2* HangingRopeStrip::makeCorners(s32 nodeCount)
{
    return putCorners(corners, nodes, nodeCount);
}

static inline void putLengths(fx32* length, const fx32* nodeLength, s32 nodeCount)
{
    *length++ = 0;
    const fx32* end = length + nodeCount - 1;
    do {
        *length++ = *nodeLength++;
    } while (length < end);
    length[-1] <<= 1;
}

void HangingRopeStrip::makeLengths(s32 nodeCount)
{
    putLengths(lengths, nodeLengths, nodeCount);
}

void HangingVineStrip::draw(const Vec3& position, fx32 length, s32 nodeCount)
{
    makeLengths(nodeCount);
    const Vec2* cornersEnd = makeCorners(nodeCount);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    strip.draw(position, corners, cornersEnd, lengths, points, length);
}

void HangingVineStrip::setup()
{
    MI_CpuClear32(nodes, sizeof(nodes));
    MI_CpuClear32(nodeLengths, sizeof(nodeLengths));
    strip.setup();
}

Vec2* HangingVineStrip::makeCorners(s32 nodeCount)
{
    return putCorners(corners, nodes, nodeCount);
}

void HangingVineStrip::makeLengths(s32 nodeCount)
{
    putLengths(lengths, nodeLengths, nodeCount);
}

void VineStrip::drawPoints(const Vec3& position, VinePoint* points, const VinePoint* end)
{
    if (points == end)
        return;
    VinePoint* next = points + 1;
    if (next == end)
        return;
    Vec2 difference = next->position.sub(points->position);
    beginStrip(position);
    u32 part = points->part;
    fx32 partStart = points->place;
    TextureHelper::bindTexture(infos[part]);
    fx32 textureY = partTextureY[part];
    G3_Begin(GX_BEGIN_TRIANGLE_STRIP);

    fx32 place = points->place - partStart;
    s32 angle = FX_Atan2Idx(difference.y, difference.x);
    {
        Vec2 side = getSide(angle + TO_THE_SIDE, VINE_HALF_WIDTH);
        Vec2 corner = points->position.add(side);
        G3_TexCoord(place, textureY);
        G3_Vtx(toVertex(corner.x), toVertex(corner.y), 0);
        Vec2 otherCorner = points->position.sub(side);
        G3_TexCoord(place, textureY + VINE_TEXTURE_WIDTH);
        G3_VtxXY(toVertex(otherCorner.x), toVertex(otherCorner.y));
    }
    VinePoint* point = next + 1;                                // the second point has no edge
    for (next += 2; next < end; next++) {
        difference = next->position.sub(point->position);
        place = point->place - partStart;
        s32 nextAngle = FX_Atan2Idx(difference.y, difference.x);
        Vec2 side = getSide(halfwayAngle(angle, nextAngle), VINE_HALF_WIDTH);
        Vec2 corner = point->position.add(side);
        G3_TexCoord(place, textureY);
        G3_VtxXY(toVertex(corner.x), toVertex(corner.y));
        Vec2 otherCorner = point->position.sub(side);
        G3_TexCoord(place, textureY + VINE_TEXTURE_WIDTH);
        G3_VtxXY(toVertex(otherCorner.x), toVertex(otherCorner.y));
        if (point->part != part) {
            part = point->part;
            G3_End();
            TextureHelper::bindTexture(infos[part]);
            textureY = partTextureY[part];
            partStart = point->place;
            G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
            G3_TexCoord(0, textureY);
            G3_VtxXY(toVertex(corner.x), toVertex(corner.y));
            G3_TexCoord(0, textureY + VINE_TEXTURE_WIDTH);
            G3_VtxXY(toVertex(otherCorner.x), toVertex(otherCorner.y));
        }
        point = next;
        angle = nextAngle;
    }
    Vec2 side = getSide(angle + TO_THE_SIDE, VINE_HALF_WIDTH);
    place = point->place - partStart;
    Vec2 corner = point->position.add(side);
    G3_TexCoord(place, textureY);
    G3_VtxXY(toVertex(corner.x), toVertex(corner.y));
    Vec2 otherCorner = point->position.sub(side);
    G3_TexCoord(place, textureY + VINE_TEXTURE_WIDTH);
    G3_VtxXY(toVertex(otherCorner.x), toVertex(otherCorner.y));
    G3_End();
}

void VineStrip::setup()
{
    TextureHelper::setupTexture(texture, infos[PART_START], 0, 0, 0);
    TextureHelper::setupTexture(texture, infos[PART_MIDDLE], GX_TEXREPEAT_S, 1, 1);
    TextureHelper::setupTexture(texture, infos[PART_END], 0, 2, 2);
}

bool VineStrip::load()
{
    return texture.load(FS::Cache::getFile(FILE_VINE_TEXTURES));
}

void VineStrip::loadFile()
{
    FS::Cache::loadFile(FILE_VINE_TEXTURES, false);
}

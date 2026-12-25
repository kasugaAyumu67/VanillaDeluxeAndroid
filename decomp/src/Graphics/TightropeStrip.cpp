// ov054
#include "Graphics/TightropeStrip.hpp"
#include "Math/Curve.hpp"
#include "Nitro/Gx.hpp"
#include "System/Cache.hpp"

#define FILE_ROPE_TEXTURE 0x5C2

#define STRIP_SCALE FX32(64)
#define TEXTURE_HEIGHT FX32(8)
#define PIECE_POINTS 4                  // of the curve for each corner
#define LEAST_WIDTH FX32(1)             // of a piece, for its slope

static inline fx16 toStrip(fx32 value) { return value >> 6; }
static inline fx32 halfway(fx32 a, fx32 b) { return (a + b) >> 1; }
static inline fx32 twiceAsFar(fx32 from, fx32 to) { return from + ((to - from) << 1); }

void TightropeStrip::draw(const Vec3& position)
{
    if (shape == HIDDEN)
        return;
    updateCurve();
    const Vec2* end = pointsEnd;
    G3_Translate(position.x, position.y, position.z);
    G3_Scale(STRIP_SCALE, STRIP_SCALE, STRIP_SCALE);
    G3_MaterialColorDiffAmb(GX_COLOR_WHITE, 0, true);
    G3_MaterialColorSpecEmi(0, 0, false);
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31, 0);
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_TexImageParam(info.textureParams);
    G3_TexPlttBase(info.paletteParams);

    G3_Begin(GX_BEGIN_QUAD_STRIP);
    const Vec2* point = points;
    const fx32* height = heights;
    G3_TexCoord(point->x << 1, 0);
    G3_Vtx(toStrip(point->x), toStrip(point->y), 0);
    G3_TexCoord(point->x << 1, TEXTURE_HEIGHT);
    G3_VtxXY(toStrip(point->x), toStrip(point->y - *height));
    point++;
    height++;
    for (; point < end; point++, height++) {
        G3_TexCoord(point->x << 1, 0);
        G3_VtxXY(toStrip(point->x), toStrip(point->y));
        G3_TexCoord(point->x << 1, TEXTURE_HEIGHT);
        G3_VtxXY(toStrip(point->x), toStrip(point->y - *height));
    }
    G3_End();
}

void TightropeStrip::setup()
{
    shape = HIDDEN;
    u32 textureParams;
    texture.getTextureParams(textureParams, 0);
    textureParams &= ~GX_TEXREPEAT_MASK;
    textureParams |= GX_TEXREPEAT_S;
    info.textureParams = textureParams;
    u32 paletteParams;
    texture.getPaletteParams(paletteParams, 0);
    info.paletteParams = paletteParams;
}

void TightropeStrip::updateCurve()
{
    static Vec2 line[5];

    if (shape == BENT_AT_ONE) {
        // The curve goes through the middle between two points: these are the ends then.
        line[0].x = twiceAsFar(corners[1].x, corners[0].x);
        line[0].y = twiceAsFar(corners[1].y, corners[0].y);
        line[1].x = corners[1].x;
        line[1].y = corners[1].y;
        line[2].x = twiceAsFar(corners[1].x, corners[3].x);
        line[2].y = twiceAsFar(corners[1].y, corners[3].y);
        pointsEnd = Curve::bendPoints(line, line + 3, points, PIECE_POINTS, FX32(1) / PIECE_POINTS);
    }
    else if (shape == BENT_AT_ONE_NEAR) {
        line[0].x = halfway(corners[0].x, corners[1].x);
        line[0].y = halfway(corners[0].y, corners[1].y);
        line[1].x = corners[1].x;
        line[1].y = corners[1].y;
        line[2].x = halfway(corners[3].x, corners[1].x);
        line[2].y = halfway(corners[3].y, corners[1].y);
        points[0].x = corners[0].x;
        points[0].y = corners[0].y;
        pointsEnd = Curve::bendPoints(line, line + 3, points + 1, PIECE_POINTS, FX32(1) / PIECE_POINTS);
        Vec2* last = pointsEnd++;
        last->x = corners[3].x;
        last->y = corners[3].y;
    }
    else {
        line[0].x = halfway(corners[0].x, corners[1].x);
        line[0].y = halfway(corners[0].y, corners[1].y);
        line[1].x = corners[1].x;
        line[1].y = corners[1].y;
        line[2].x = halfway(corners[2].x, corners[1].x);
        line[2].y = halfway(corners[2].y, corners[1].y);
        line[3].x = corners[2].x;
        line[3].y = corners[2].y;
        line[4].x = halfway(corners[3].x, corners[2].x);
        line[4].y = halfway(corners[3].y, corners[2].y);
        points[0].x = corners[0].x;
        points[0].y = corners[0].y;
        pointsEnd = Curve::bendPoints(line, line + 5, points + 1, PIECE_POINTS, FX32(1) / PIECE_POINTS);
        Vec2* last = pointsEnd++;
        last->x = corners[3].x;
        last->y = corners[3].y;
    }
    updateHeights();
    limitHeights();
}

void TightropeStrip::limitHeights()
{
    const Vec2* point = points;
    const Vec2* before = points;
    const Vec2* last = pointsEnd - 1;
    fx32* height = heights;
    const fx32* heightBefore = heights;
    if (point[1].y < point->y) {
        fx32 lower = point[1].y - height[1];
        if (lower > point->y - height[0])
            height[0] = point->y - lower;
    }
    point++;
    height++;
    while (point < last) {
        if (point[1].y < point->y) {
            fx32 lower = point[1].y - height[1];
            if (lower > point->y - height[0])
                height[0] = point->y - lower;
        }
        else if (before->y < point->y) {
            fx32 lower = before->y - *heightBefore;
            if (lower > point->y - height[0])
                height[0] = point->y - lower;
        }
        point++;
        before++;
        height++;
        heightBefore++;
    }
    if (before->y < point->y) {
        fx32 lower = before->y - *heightBefore;
        if (lower > point->y - height[0])
            height[0] = point->y - lower;
    }
}

void TightropeStrip::updateHeights()
{
    const Vec2* last = pointsEnd - 1;
    fx32* height = heights;
    fx32 value;
    for (const Vec2* point = points; point < last; point++) {
        fx32 x = point[1].x - point->x;
        if (x >= 0 && x < LEAST_WIDTH)
            x = LEAST_WIDTH;
        else if (x < 0 && x > -LEAST_WIDTH)
            x = -LEAST_WIDTH;
        value = getHeight(x, point[1].y - point->y);
        *height++ = value;
    }
    *height = value;
}

fx32 TightropeStrip::getHeight(fx32 x, fx32 y)
{
    fx32 slope = FX_Div(y, x);
    fx32 square = FX_Mul(slope, slope) + FX32(1);
    return FX_Mul(FX_InvSqrt(square), square) << 2;
}

bool TightropeStrip::load()
{
    return texture.load(FS::Cache::getFile(FILE_ROPE_TEXTURE));
}

bool TightropeStrip::loadFile()
{
    FS::Cache::loadFile(FILE_ROPE_TEXTURE, false);
    return true;
}

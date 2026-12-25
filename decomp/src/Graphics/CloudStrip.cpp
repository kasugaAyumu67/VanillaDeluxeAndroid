// ov060
#include "Graphics/CloudStrip.hpp"
#include "Graphics/TextureHelper.hpp"
#include "Math/Curve.hpp"
#include "Nitro/Gx.hpp"
#include "System/Cache.hpp"

enum { FILE_CLOUD_TEXTURE = 0x544 };

enum {                                      // in the file
    TEXTURE_MIDDLE,
    TEXTURE_LEFT,
    TEXTURE_RIGHT
};

#define TEXTURE_HEIGHT FX32(32)
#define LOWER_EDGE -0x400                   // the same for all of the strip: 16 pixels below its position

static inline fx16 toStrip(fx32 value) { return value >> 6; }

static inline void drawEdge(const Vec2& point, fx32 startX)
{
    G3_TexCoord(point.x - startX, 0);
    G3_VtxXY(toStrip(point.x), toStrip(point.y));
    G3_TexCoord(point.x - startX, TEXTURE_HEIGHT);
    G3_VtxXY(toStrip(point.x), LOWER_EDGE);
}

void CloudStrip::draw(const Vec3& position, const Vec2* corners, const Vec2* cornersEnd, Vec2* points)
{
    const Vec2* end = Curve::bendPoints(corners, cornersEnd, points, PIECE_POINTS, FX32(1) / PIECE_POINTS);
    TextureHelper::beginRender(position, TextureHelper::vertexScale);
    G3_TexPlttBase(paletteParams);

    const Vec2* point = points;
    fx32 startX = point->x;
    G3_TexImageParam(leftParams);
    G3_Begin(GX_BEGIN_QUAD_STRIP);
    G3_TexCoord(0, 0);
    G3_Vtx(toStrip(point->x), toStrip(point->y), 0);
    G3_TexCoord(0, TEXTURE_HEIGHT);
    G3_VtxXY(toStrip(point->x), LOWER_EDGE);
    point++;
    do {
        drawEdge(*point++, startX);
    } while (point < points + PIECE_POINTS + 1);
    G3_End();

    point--;
    startX = point->x;
    G3_TexImageParam(middleParams);
    G3_Begin(GX_BEGIN_QUAD_STRIP);
    do {
        drawEdge(*point++, startX);
    } while (point < end - PIECE_POINTS);
    G3_End();

    point--;
    startX = point->x;
    G3_TexImageParam(rightParams);
    G3_Begin(GX_BEGIN_QUAD_STRIP);
    do {
        drawEdge(*point++, startX);
    } while (point < end);
    G3_End();
}

void CloudStrip::setup()
{
    middleParams = TextureHelper::getTextureParams(texture, TEXTURE_MIDDLE) | GX_TEXREPEAT_S;
    leftParams = TextureHelper::getTextureParams(texture, TEXTURE_LEFT);
    rightParams = TextureHelper::getTextureParams(texture, TEXTURE_RIGHT);
    paletteParams = TextureHelper::getPaletteParams(texture, 0);
}

bool CloudStrip::load()
{
    return texture.load(FS::Cache::getFile(FILE_CLOUD_TEXTURE));
}

void CloudStrip::loadFile()
{
    FS::Cache::loadFile(FILE_CLOUD_TEXTURE, false);
}

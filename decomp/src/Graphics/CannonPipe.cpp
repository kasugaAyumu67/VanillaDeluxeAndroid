// ov010
#include "Graphics/CannonPipe.hpp"
#include "Graphics/Texture.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "System/Cache.hpp"

enum { FILE_PIPES = 0xC70406F9 };

#define PIPE_RADIUS FX32(16)
#define MOUTH_LENGTH FX32(16)
#define VERTEX_SCALE FX32(32)
#define TO_VERTEX(x) ((x) >> 5)

enum { SQUASH_PARTS = 4 };              // what the squashed segment is drawn in
#define SQUASH_FIRST_PHASE 0x6000
#define SQUASH_PHASE_STEP 0x2000

const u32 CannonPipe::textureIDs[TEXTURE_COUNT] = { 18, 19, 20, 21, 6, 8 };

bool CannonPipe::setupTextures()
{
    NNSG3dResTex* texture = NNS_G3dGetTex(FS::Cache::getFile(FILE_PIPES));
    for (s32 i = 0; i < TEXTURE_COUNT; i++) {
        u32 textureParams;
        if (!G3D::getTextureParams(texture, textureIDs[i], textureParams))
            return false;
        u32 paletteParams;
        if (!G3D::getPaletteParams(texture, 0, paletteParams))
            return false;
        textures[i].set(textureParams, paletteParams);
    }
    return true;
}

void StageTileRenderer::loadPipeTextures()
{
    FS::Cache::loadFile(FILE_PIPES, false);
}

void TextureInfo::set(u32 texture, u32 palette)
{
    textureParams = texture;
    paletteParams = palette;
}

void CannonPipe::render(const Vec3& position, const Segment* segments, const Segment* end, fx32 squash)
{
    G3_Translate(position.x, position.y, position.z);
    G3_Scale(VERTEX_SCALE, VERTEX_SCALE, VERTEX_SCALE);
    G3_MaterialColorDiffAmb(GX_COLOR_WHITE, 0, true);
    G3_MaterialColorSpecEmi(0, 0, false);
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31, 0);
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    draw(segments, end, squash);
}

inline void CannonPipe::Point::set(fx32 pixelX, fx32 pixelY)
{
    x = TO_VERTEX(pixelX);
    y = TO_VERTEX(pixelY);
}

inline void CannonPipe::Edge::set(fx32 x, fx32 y, u16 angle)
{
    middle.set(x, y);
    left.set(x + (FX_Cos(angle + 0x4000) << 4), y + (FX_Sin(angle + 0x4000) << 4));
    right.set(x + (FX_Cos(angle - 0x4000) << 4), y + (FX_Sin(angle - 0x4000) << 4));
}

inline void CannonPipe::drawPart(const Edge& from, const Edge& to, fx32 textureFrom, fx32 textureTo, s32 texture)
{
    drawQuad(from.left, from.middle, to.left, to.middle, textureFrom, textureTo, textures[texture]);
    drawQuad(from.middle, from.right, to.middle, to.right, textureFrom, textureTo, textures[texture + TEXTURE_RIGHT]);
}

void CannonPipe::draw(const Segment* segments, const Segment* end, fx32 squash)
{
    fx32 x = 0;
    fx32 y = 0;
    fx32 length = segments->length;
    s32 angle = segments->angle;
    const Segment* next = segments + 1;
    fx32 left = getLength(segments, end);       // to the end: the picture's place too
    Edge from;
    from.set(x, y, angle);
    Edge to;
    fx32 leftAfter;
    do {
        x += FX_Mul(FX_Cos(angle), length);
        y += FX_Mul(FX_Sin(angle), length);
        leftAfter = left - length;
        s32 nextAngle = next->angle;
        u16 halfTurn = (s16)(nextAngle - angle) >> 1;
        to.set(x, y, angle + halfTurn);
        drawPart(from, to, left, leftAfter, TEXTURE_LEFT);
        from = to;
        length = next->length;
        next++;
        left = leftAfter;
        angle = nextAngle;
    } while (next < end);

    // The last segment before the mouth: a sine makes it thicker.
    fx32 half = (length - squash) >> 1;
    fx16 cos = FX_Cos(angle);
    fx16 sin = FX_Sin(angle);
    fx16 leftSin = FX_Sin(angle + 0x4000);
    fx16 leftCos = FX_Cos(angle + 0x4000);
    fx16 rightSin = FX_Sin(angle - 0x4000);
    fx16 rightCos = FX_Cos(angle - 0x4000);
    u16 phase = SQUASH_FIRST_PHASE;
    fx32 partX;
    fx32 partY;
    for (s32 i = 0; i < SQUASH_PARTS; i++) {
        fx32 along = FX_Mul(FX_Cos(phase), half) + half;
        fx32 radius = FX_Mul(squash, FX_Sin(phase)) + PIPE_RADIUS;
        partX = FX_Mul(cos, along) + x;
        partY = FX_Mul(sin, along) + y;
        to.middle.set(partX, partY);
        to.left.set(FX_Mul(radius, leftCos) + partX, FX_Mul(radius, leftSin) + partY);
        to.right.set(FX_Mul(radius, rightCos) + partX, FX_Mul(radius, rightSin) + partY);
        fx32 partEnd = leftAfter - along;
        drawPart(from, to, left, partEnd, TEXTURE_LEFT);
        from = to;
        left = partEnd;
        phase -= SQUASH_PHASE_STEP;
    }

    to.set(partX + FX_Mul(cos, MOUTH_LENGTH), partY + FX_Mul(sin, MOUTH_LENGTH), angle);
    drawPart(from, to, FX32(16), 0, TEXTURE_LEFT_MOUTH);
}

void CannonPipe::drawQuad(const Point& fromLeft, const Point& fromRight, const Point& toLeft, const Point& toRight,
                          fx32 textureFrom, fx32 textureTo, const TextureInfo& texture)
{
    G3_TexImageParam(texture.textureParams);
    G3_TexPlttBase(texture.paletteParams);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, textureFrom);
    G3_Vtx(fromLeft.x, fromLeft.y, 0);
    G3_TexCoord(FX32(16), textureFrom);
    G3_VtxXY(fromRight.x, fromRight.y);
    G3_TexCoord(FX32(16), textureTo);
    G3_VtxXY(toRight.x, toRight.y);
    G3_TexCoord(0, textureTo);
    G3_VtxXY(toLeft.x, toLeft.y);
    G3_End();
}

fx32 CannonPipe::getLength(const Segment* segments, const Segment* end)
{
    fx32 length = 0;
    do {
        length += segments->length;
        segments++;
    } while (segments < end);
    return length;
}

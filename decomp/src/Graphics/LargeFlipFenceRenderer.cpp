// ov010
#include "Graphics/LargeFlipFenceRenderer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "System/Cache.hpp"

enum { FILE_LARGE_FENCE = 0x52D };

#define TEXPARAM_REPEAT_FLIP 0xF0000

#define VIEW_DISTANCE FX32(256)         // of the eye from the middle of the panel
#define HALF_WIDTH 96                   // pixels
#define HALF_HEIGHT FX32(32)

// Vertices have 1/32 of their size in pixels.
#define VERTEX_SCALE FX32(32)
#define TO_VERTEX(x) ((x) >> 5)

void LargeFlipFenceRenderer::transformPosition(const Vec3& position, Vec3& out) const
{
    fx16 cos = FX_Cos(rotation);
    fx16 sin = FX_Sin(rotation);
    fx32 x = position.x;
    fx32 z = position.z;
    fx32 depth = FX_Mul(x, sin) - FX_Mul(z, cos);
    fx32 distance = depth + VIEW_DISTANCE;
    out.z = -depth;
    out.x = FX_Div((FX_Mul(x, cos) + FX_Mul(z, sin)) << 8, distance);
    out.y = FX_Div(position.y << 8, distance);
}

void LargeFlipFenceRenderer::render(const Vec3& position)
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    fx32 x = position.x;
    fx32 y = position.y;
    fx32 z = position.z;
    if (Stage::cameraZoom[Game::localPlayerID] != FX32(1)) {
        x += FX32(1);
        y -= FX32(1);
    }
    G3_Translate(x, y, z);
    G3_Scale(VERTEX_SCALE, VERTEX_SCALE, VERTEX_SCALE);
    G3_MaterialColorDiffAmb(GX_COLOR_WHITE, 0, true);
    G3_MaterialColorSpecEmi(0, 0, false);
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31, 0);
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_TexImageParam(textureInfo.textureParams);
    G3_TexPlttBase(textureInfo.paletteParams);

    G3_Begin(GX_BEGIN_QUAD_STRIP);
    fx32 s = 0;
    for (const VertexPair* pair = vertices; pair < &vertices[PAIR_COUNT]; pair++) {
        G3_TexCoord(s, 0);
        G3_Vtx(pair->top.x, pair->top.y, pair->top.z);
        G3_TexCoord(s, FX32(64));
        G3_Vtx(pair->bottom.x, pair->bottom.y, pair->bottom.z);
        s += FX32(96);
    }
    G3_End();
}

void LargeFlipFenceRenderer::init(u16 rotation_)
{
    rotation = rotation_;
    computeVertices();
    u32 params;
    texture.getTextureParams(params, 0);
    params &= ~TEXPARAM_REPEAT_FLIP;
    textureInfo.textureParams = params;
    u32 paletteParams;
    texture.getPaletteParams(paletteParams, 0);
    textureInfo.paletteParams = paletteParams;
}

bool LargeFlipFenceRenderer::setupTexture()
{
    return texture.load(FS::Cache::getFile(FILE_LARGE_FENCE));
}

void LargeFlipFenceRenderer::loadTexture()
{
    FS::Cache::loadFile(FILE_LARGE_FENCE, false);
}

void LargeFlipFenceRenderer::computeVertices()
{
    fx16 cos = FX_Cos(rotation);
    fx16 sin = FX_Sin(rotation);
    fx32 x = cos * -HALF_WIDTH;
    fx32 z = sin * -HALF_WIDTH;
    for (VertexPair* pair = vertices; pair < &vertices[PAIR_COUNT]; pair++) {
        fx32 distance = z + VIEW_DISTANCE;
        fx16 vertexZ = TO_VERTEX(-z);
        pair->top.z = vertexZ;
        pair->bottom.z = vertexZ;
        fx16 vertexX = TO_VERTEX(FX_Div(x << 8, distance));
        pair->top.x = vertexX;
        pair->bottom.x = vertexX;
        fx32 height = FX_Div(HALF_HEIGHT << 8, distance);
        pair->top.y = TO_VERTEX(height);
        pair->bottom.y = TO_VERTEX(-height);
        x += cos * HALF_WIDTH;
        z += sin * HALF_WIDTH;
    }
}

#include "Graphics/QuadStrip.hpp"
#include "Game/Game.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"

namespace QuadStrip {

const Vertex* vertices;
const u32* texCoords;
u32 texImageParam;
s32 vertexCount;
u32 texPlttBase;
Vec3 scale;

static inline void sendQuads(const Vertex* vertex, const u32* texCoord, s32 edgeCount)
{
    G3_TexImageParam(texImageParam);
    G3_TexPlttBase(texPlttBase);
    G3_Begin(GX_BEGIN_QUAD_STRIP);
    G3_DirectTexCoord(texCoord[0]);
    G3_Vtx(vertex[0].x, vertex[0].y, 0);
    G3_DirectTexCoord(texCoord[1]);
    G3_VtxXY(vertex[1].x, vertex[1].y);
    for (s32 i = 1; i < edgeCount; i++) {
        texCoord += 2;
        vertex += 2;
        G3_DirectTexCoord(texCoord[0]);
        G3_VtxXY(vertex[0].x, vertex[0].y);
        G3_DirectTexCoord(texCoord[1]);
        G3_VtxXY(vertex[1].x, vertex[1].y);
    }
    G3_End();
}

void draw()
{
    s32 edgeCount = vertexCount >> 1;
    if (vertices == NULL || texCoords == NULL || vertexCount < 4 || vertexCount & 1)
        return;
    sendQuads(vertices, texCoords, edgeCount);
}

void draw(const Vec3& position)
{
    s32 edgeCount = vertexCount >> 1;
    if (vertices == NULL || texCoords == NULL || vertexCount < 4 || vertexCount & 1)
        return;
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    G3_Translate(position.x, position.y, position.z);
    G3_Scale(scale.x, scale.y, scale.z);
    G3_MaterialColorDiffAmb(0x7FFF, 0, true);
    G3_MaterialColorSpecEmi(0, 0, false);
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 3, 31, 0);
    sendQuads(vertices, texCoords, edgeCount);
}

}

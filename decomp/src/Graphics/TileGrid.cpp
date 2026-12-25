// ov010
#include "Graphics/TileGrid.hpp"
#include "Game/Game.hpp"
#include "Graphics/Texture.hpp"
#include "Graphics/TextureHelper.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "System/Cache.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

// In the units of the scale: 16 pixels.
enum { TILE_SIZE = FX16(0.25) };
#define TILE_TEXCOORD(s, t) ((s) << 4 | (t) << 20)

// Of textureSources, without the palettes' offsets.
static TextureInfo sourceTextures[StageTileRenderer::TEXTURE_COUNT - 1];

void TileGrid::render(const Vec3& position, const Vec3& pivot, u32 alpha, u16 angle)
{
    G3_Translate(position.x, position.y, position.z);
    G3_Scale(FX32(64), FX32(64), FX32(64));
    TextureHelper::setDefaultColor();
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, 0, alpha, 0);
    TextureHelper::setTextureIndentity();
    const TextureInfo** tile = tiles[0];
#ifdef NSMB_PC
    PC_tagHeld = true;
#endif
    for (fx16 y = 0; y < ROWS * TILE_SIZE; y += TILE_SIZE) {
        for (fx16 x = 0; x < COLUMNS * TILE_SIZE; x += TILE_SIZE) {
            if (*tile != NULL) {
#ifdef NSMB_PC
                PC_tag3D(PC_OWNER_TILE | (position.x / FX32(16) + x / TILE_SIZE & 0xFFF) << 12
                             | (position.y / FX32(16) + y / TILE_SIZE & 0xFFF), 0);
#endif
                TextureHelper::bindTexture(**tile);
                G3_Begin(GX_BEGIN_QUADS);
                G3_DirectTexCoord(TILE_TEXCOORD(0, 0));
                G3_Vtx(x, y + TILE_SIZE, 0);
                G3_DirectTexCoord(TILE_TEXCOORD(0, 16));
                G3_VtxXY(x, y);
                G3_DirectTexCoord(TILE_TEXCOORD(16, 16));
                G3_VtxXY(x + TILE_SIZE, y);
                G3_DirectTexCoord(TILE_TEXCOORD(16, 0));
                G3_VtxXY(x + TILE_SIZE, y + TILE_SIZE);
                G3_End();
            }
            tile++;
        }
    }
#ifdef NSMB_PC
    PC_tagHeld = false;
#endif
}

void TileGrid::fill(const TextureInfo* newTile)
{
    for (const TextureInfo** tile = tiles[0]; tile < tiles[0] + ROWS * COLUMNS; tile++)
        *tile = newTile;
}

void StageTileRenderer::render(const Vec3& position, const Vec3& pivot, u32 alpha, u16 angle)
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    grid.render(position, pivot, alpha, angle);
}

void StageTileRenderer::setup()
{
    setupTextures();
    clear(0);
}

void StageTileRenderer::clear(u32 tile)
{
    grid.fill(tile != 0 ? &textures[tile] : NULL);
}

void StageTileRenderer::setupTextures()
{
    for (s32 i = 1; i < TEXTURE_COUNT; i++) {
        textures[i].textureParams = sourceTextures[i - 1].textureParams;
        textures[i].paletteParams = sourceTextures[i - 1].paletteParams + textureSources[i - 1].paletteOffset;
    }
}

bool StageTileRenderer::prepare()
{
    return true;
}

void StageTileRenderer::loadTextures()
{
    s32 count = Game::isVS() ? PIPE_TEXTURE_COUNT : TEXTURE_COUNT - 1;
    for (s32 i = 0; i < count; i++) {
        void* file = FS::Cache::loadFile(textureSources[i].fileID, false);
        if (file == NULL)
            continue;
        NNSG3dResTex* texture = NNS_G3dGetTex(file);
        if (texture == NULL)
            continue;
        G3D::getTextureParams(texture, textureSources[i].textureID, sourceTextures[i].textureParams);
        G3D::getPaletteParams(texture, 0, sourceTextures[i].paletteParams);
    }
}

StageTileRenderer::~StageTileRenderer()
{
}

StageTileRenderer::StageTileRenderer()
{
}

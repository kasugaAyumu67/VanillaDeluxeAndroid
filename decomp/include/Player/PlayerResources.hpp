#pragma once

#include "Game/Game.hpp"
#include "Nitro/G3d.hpp"
#include "System/Cache.hpp"

// The files of the players' models, and what is kept of their materials: a model gets the textures and palette of another
// suit without its file.
namespace PlayerResources {

enum PlayerFile {
    FILE_PL2 = 0x6E0,
    FILE_PL_LUIGI,
    FILE_PL,
    FILE_PL_MAP,                            // the animations on the world map
    FILE_PL_MARIO,
    FILE_PLNOVS = 0x6E6,
    FILE_CAP_ANIMATIONS = 0xC51B06CE,
    FILE_MARIO_CAP = 0xC51C06CF,
    FILE_LUIGI = 0xC52006D5,
    FILE_LUIGI_CAP = 0xC52106D0,
    FILE_LUIGI_DEAD_HEAD = 0xC52206D1,
    FILE_LUIGI_DEAD_HEAD_NO_CAP = 0xC52306D2,
    FILE_LUIGI_HEAD_CAP = 0xC52406D3,
    FILE_LUIGI_HEAD_NO_CAP = 0xC52506D4,
    FILE_LUIGI_MODEL = 0xC52606D6,
    FILE_MARIO = 0xC52706DB,
    FILE_MARIO_DEAD_HEAD = 0xC52806D7,
    FILE_MARIO_DEAD_HEAD_NO_CAP = 0xC52906D8,
    FILE_MARIO_HEAD_CAP = 0xC52A06D9,
    FILE_MARIO_HEAD_NO_CAP = 0xC52B06DA,
    FILE_MARIO_MODEL = 0xC52C06DC,
    FILE_SHELL = 0xC52D06DD
};

// The large body or head is the first model of its file, the small one the second.
enum { LARGE, SMALL };

// Of each character's textures and palettes: in Game::playerTextureParams and Game::playerPaletteParams.
enum TextureSlot {
    TEXTURE_BODY = 0,
    TEXTURE_HEAD_CAP = 2,
    TEXTURE_HEAD_NO_CAP = 6,
    TEXTURE_DEAD_HEAD = 10,
    TEXTURE_DEAD_HEAD_NO_CAP = 14,
    TEXTURE_SLOTS = 16
};

enum PaletteSlot {
    PALETTE_BODY = 0,
    PALETTE_HEAD = 2,
    PALETTE_DEAD_HEAD = 4,
    PALETTE_SLOTS = 6
};

inline NNSG3dResMdlSet* loadModels(u32 fileID)
{
    return NNS_G3dGetMdlSet(FS::Cache::loadFile(fileID, true));
}

inline NNSG3dResMat* getMaterials(const NNSG3dResMdlSet* models, u32 index)
{
    return NNS_G3dGetMat(NNS_G3dGetMdlByIdx(models, index));
}

inline void keepPalette(const NNSG3dResMat* materials, u32 index, s32 slot)
{
    Game::setPlayerPaletteParams(slot, NNS_G3dGetMatDataByIdx(materials, index)->texPlttBase);
}

inline void keepTextures(const NNSG3dResMat* materials, s32 slot)
{
    for (u32 i = 0; i < materials->dict.numEntry; i++)
        Game::setPlayerTextureParams(slot + i, NNS_G3dGetMatDataByIdx(materials, i)->texImageParam);
}

inline void keepBody(const NNSG3dResMat* materials, s32 paletteSlot, s32 textureSlot)
{
    keepPalette(materials, 0, paletteSlot);
    Game::setPlayerTextureParams(textureSlot, NNS_G3dGetMatDataByIdx(materials, 0)->texImageParam);
}

// The palette is the second material's.
inline void keepHead(const NNSG3dResMat* materials, s32 paletteSlot, s32 textureSlot)
{
    keepPalette(materials, 1, paletteSlot);
    keepTextures(materials, textureSlot);
}

}

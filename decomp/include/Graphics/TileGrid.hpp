#pragma once

#include "Math/Vec.hpp"

// What the 3D engine takes to draw with a texture.
struct TextureInfo {
    u32 textureParams;
    u32 paletteParams;

    void set(u32 texture, u32 palette);
};
CHECK_SIZEOF(TextureInfo, 8);

// A picture of textured squares, 16 pixels wide: enough for a screen at the smallest scale.
class TileGrid {
public:
    enum { COLUMNS = 28, ROWS = 22 };

    const TextureInfo* tiles[ROWS][COLUMNS];        // the lowest row first; NULL shows nothing

    // position: of the lower left corner. The pivot and the angle aren't used.
    void render(const Vec3& position, const Vec3& pivot, u32 alpha, u16 angle);
    void fill(const TextureInfo* tile);
};
CHECK_SIZEOF(TileGrid, 0x9A0);

// Draws the stage's tiles that aren't part of a background: the see-through and the large ones.
class StageTileRenderer {
public:
    enum { TEXTURE_COUNT = 143 };

    TileGrid grid;
    TextureInfo textures[TEXTURE_COUNT];            // by the numbers in StageLayout::modelTileMap; 0 is none

    StageTileRenderer();
    virtual ~StageTileRenderer();

    static void loadTextures();
    static void loadPipeTextures();
    bool prepare();                                 // does nothing
    void setup();
    void setupTextures();
    void clear(u32 tile);                           // fills the grid with it

    void render(const Vec3& position, const Vec3& pivot, u32 alpha, u16 angle);

    struct TextureSource {
        u32 fileID;
        u32 textureID;                              // in that file
        u16 paletteOffset;
    };

    enum { PIPE_TEXTURE_COUNT = 68 };               // the first ones, all that Mario vs. Luigi has

    static const TextureSource textureSources[TEXTURE_COUNT - 1];
};
CHECK_SIZEOF(StageTileRenderer, 0xE1C);

#include "Graphics/Font.hpp"
#include "System/FS.hpp"

Font::System Font::system;

namespace Font {

#define MAIN_FONT_FILE 0xCA03
#define LOADING_FONT_FILE 0xCA04

const u32 scriptFileIDList[5] = { 0x737, 0x738, 0xCA02, 0x739, 0xC92B };

FontTile mvslLoadingTiles[1] = {
    { 0, 0, 0, FONT_TILE_16x16 }
};

FontTile mvslModeMenuTiles[4] = {
    { 0, 0, 0, FONT_TILE_64x32 }, { 8, 0, 32, FONT_TILE_64x32 }, { 16, 0, 64, FONT_TILE_64x32 }, { 24, 0, 96, FONT_TILE_32x32 }
};

FontTile selectFileTiles[4] = {
    { 0, 0, 0, FONT_TILE_64x32 }, { 8, 0, 32, FONT_TILE_64x32 }, { 16, 0, 64, FONT_TILE_64x32 }, { 24, 0, 96, FONT_TILE_64x32 }
};

FontTile mvslResultScreenTiles[5] = {
    { 0, 0, 0, FONT_TILE_32x16 }, { 4, 0, 8, FONT_TILE_32x16 }, { 8, 0, 16, FONT_TILE_32x16 }, { 12, 0, 24, FONT_TILE_32x16 },
    { 16, 0, 32, FONT_TILE_16x16 }
};

FontTile mvslSelectMenuTiles[12] = {
    { 0, 0, 0, FONT_TILE_64x64 }, { 8, 0, 64, FONT_TILE_64x64 }, { 16, 0, 128, FONT_TILE_64x64 }, { 24, 0, 192, FONT_TILE_16x32 },
    { 24, 4, 200, FONT_TILE_16x32 }, { 0, 8, 208, FONT_TILE_64x32 }, { 8, 8, 240, FONT_TILE_64x32 },
    { 16, 8, 272, FONT_TILE_64x32 }, { 24, 8, 304, FONT_TILE_16x32 }, { 26, 0, 312, FONT_TILE_8x32 },
    { 26, 4, 316, FONT_TILE_8x32 }, { 26, 8, 320, FONT_TILE_8x32 }
};

FontTile yesNoOptionTiles[2] = {
    { 0, 0, 0, FONT_TILE_32x16 }, { 4, 0, 8, FONT_TILE_32x16 }
};

FontTile gameTextboxTiles[8] = {
    { 0, 0, 0, FONT_TILE_64x64 }, { 8, 0, 64, FONT_TILE_64x64 }, { 16, 0, 128, FONT_TILE_64x64 }, { 24, 0, 192, FONT_TILE_32x64 },
    { 0, 8, 224, FONT_TILE_64x32 }, { 8, 8, 256, FONT_TILE_64x32 }, { 16, 8, 288, FONT_TILE_64x32 }, { 24, 8, 320, FONT_TILE_32x32 }
};

void renderBuffer()
{
    system.fontRenderer.uploadBuffer();
}

void updateFont()
{
    system.fontRenderer.renderFontStrings();
}

void initMainFonts()
{
    loadFont(&system.mainFont, MAIN_FONT_FILE);
    loadFont(&system.loadingFont, LOADING_FONT_FILE);
    system.fontRenderer.resetSpecialCaches();
}

FontRenderer* getFontRenderer()
{
    return &system.fontRenderer;
}

BMGReader* getBMGReader()
{
    return &system.bmgReader;
}

NNSG2dFont* getLoadingFont()
{
    return &system.loadingFont;
}

NNSG2dFont* getMainFont()
{
    return &system.mainFont;
}

void loadFontInternal(NNSG2dFont* font, u32 fileID)
{
    NNS_G2dFontInitAuto(font, FS::loadExtFile(fileID));
}

void loadFont(NNSG2dFont* font, u32 fileID)
{
    loadFontInternal(font, fileID);
}

u32 getScriptFileID(u32 index)
{
    return scriptFileIDList[index];
}

System::~System()
{
}

}

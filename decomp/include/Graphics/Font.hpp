#pragma once

#include "Graphics/BMGReader.hpp"
#include "Graphics/FontRenderer.hpp"

namespace Font {

enum ScriptFile { SCRIPT_COURSE, SCRIPT_DATA, SCRIPT_ERROR, SCRIPT_GAME, SCRIPT_VS };

struct System {
    NNSG2dFont mainFont;
    NNSG2dFont loadingFont;         // the signs of the loading icon
    BMGReader bmgReader;
    FontRenderer fontRenderer;

    System() {}
    ~System();
};
CHECK_SIZEOF(System, 0x1898);

extern System system;

extern const u32 scriptFileIDList[5];
extern FontTile mvslLoadingTiles[1];
extern FontTile mvslModeMenuTiles[4];
extern FontTile selectFileTiles[4];
extern FontTile mvslResultScreenTiles[5];
extern FontTile mvslSelectMenuTiles[12];
extern FontTile yesNoOptionTiles[2];
extern FontTile gameTextboxTiles[8];

NNSG2dFont* getMainFont();
NNSG2dFont* getLoadingFont();
BMGReader* getBMGReader();
FontRenderer* getFontRenderer();
void initMainFonts();
void updateFont();                  // draws the texts that wait
void renderBuffer();                // and copies them to video memory, when the screens aren't drawn
u32 getScriptFileID(u32 index);     // ScriptFile
void loadFont(NNSG2dFont* font, u32 fileID);
void loadFontInternal(NNSG2dFont* font, u32 fileID);

}

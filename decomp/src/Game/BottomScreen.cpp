// ov000
#include "Game/BottomScreen.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/UI.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"

enum {                                  // of uiStudio
    FILE_STAGE_PALETTES = 0x75A,
    FILE_STAGE_SWAPPED_PALETTES = 0x75B,
    FILE_MENU_BACKGROUND_TILES = 0x770,
    FILE_MENU_BACKGROUND_PALETTE = 0x771,
    FILE_MENU_BACKGROUND_SCREEN = 0x772,
    FILE_MENU_PICTURES_TILES = 0x773,
    FILE_MENU_PICTURES_PALETTE = 0x774,
    FILE_OPTIONS_PALETTES = 0x775,
    FILE_MAP_BNBL = 0x77D,
    FILE_MAP_BNCL = 0x77E,
    FILE_MAP_BNCD = 0x77F,
    FILE_MAP_PALETTES = 0x780,
    FILE_STAGE_BNBL = 0x784,
    FILE_STAGE_BNCL = 0x785,
    FILE_STAGE_TILES = 0x786,
    FILE_OPTIONS_BNBL = 0x79A,
    FILE_OPTIONS_BNCL = 0x79B,
    FILE_OPTIONS_TILES = 0x79C
};

#define MENU_PICTURES_TILE 0x10A
#define MENU_PICTURES_PALETTE 14
#define MENU_BACKGROUND_PALETTE 13
#define TILE_SIZE 32
#define PALETTE_SIZE 32

void* BottomScreen::swappedPalettes;
u32 BottomScreen::swappedPalettesSize;
s32 BottomScreen::pages[2];
void* BottomScreen::palettes;
u32 BottomScreen::palettesSize;
void* BottomScreen::tiles;
u32 BottomScreen::tilesSize;
void* BottomScreen::optionsTiles;
u32 BottomScreen::optionsTilesSize;
void* BottomScreen::optionsPalettes;
u32 BottomScreen::optionsPalettesSize;

// In Mario vs. Luigi each console goes through both players' lower screens and shows its own.
static inline s32 getScreenCount()
{
    return Game::isVS() ? 2 : 1;
}

void BottomScreen::renderOptions(s32 playerID)
{
    OptionsMenu::render();
}

void BottomScreen::restoreHUD(s32 playerID)
{
    OptionsMenu::restoreStage();
    pages[playerID] = OptionsMenu::step;
}

void BottomScreen::updateOptions(s32 playerID)
{
    OptionsMenu::update();
    pages[playerID] = OptionsMenu::step;
}

void BottomScreen::loadOptions(s32 playerID)
{
    OptionsMenu::load();
    pages[playerID] = OptionsMenu::step;
}

void BottomScreen::slideIn(s32 playerID)
{
    if (OptionsMenu::step == OptionsMenu::MENU_COMES)
        OptionsMenu::slideIn();
    else
        OptionsMenu::slideHUDIn();
    pages[playerID] = OptionsMenu::step;
}

void BottomScreen::slideOut(s32 playerID)
{
    switch (OptionsMenu::step) {
    case OptionsMenu::HUD_LEAVES:
        OptionsMenu::slideHUDOut();
        break;
    case OptionsMenu::OK_GOES_DOWN:
        OptionsMenu::pressOK();
        break;
    case OptionsMenu::OK_COMES_UP:
        OptionsMenu::releaseOK();
        break;
    case OptionsMenu::WAITING:
        OptionsMenu::wait();
        break;
    case OptionsMenu::MENU_LEAVES:
        OptionsMenu::slideOut();
        break;
    }
    pages[playerID] = OptionsMenu::step;
}

void BottomScreen::showMapGraphics()
{
    UI::bncdSub = (BNCD*)FS::Cache::getFile(FILE_MAP_BNCD);
    UI::bnclSub = (BNCL*)FS::Cache::getFile(FILE_MAP_BNCL);
    UI::bnbl = (BNBL*)FS::Cache::getFile(FILE_MAP_BNBL);
    void* bitmap = UI::bncdSub->getBitmapData();
    GXS_LoadOBJ(bitmap, 0, UI::bncdSub->getBitmapDataSize());
    MIi_CpuCopyFast(palettes, (void*)GXS_OBJ_PLTT, palettesSize);
}

void BottomScreen::showOptionsGraphics()
{
    UI::bnclSub = (BNCL*)FS::Cache::getFile(FILE_OPTIONS_BNCL);
    UI::bnbl = (BNBL*)FS::Cache::getFile(FILE_OPTIONS_BNBL);
    MIi_CpuCopyFast(optionsTiles, (void*)GXS_VRAM_OBJ, optionsTilesSize);
    MIi_CpuCopyFast(optionsPalettes, (void*)GXS_OBJ_PLTT, optionsPalettesSize);
}

void BottomScreen::showStageGraphics()
{
    UI::bnclSub = (BNCL*)FS::Cache::getFile(FILE_STAGE_BNCL);
    UI::bnbl = (BNBL*)FS::Cache::getFile(FILE_STAGE_BNBL);
    MIi_CpuCopyFast(tiles, (void*)GXS_VRAM_OBJ, tilesSize);
    MIi_CpuCopyFast(palettes, (void*)GXS_OBJ_PLTT, palettesSize);
}

void BottomScreen::loadMapGraphics()
{
    FS::Cache::loadFile(FILE_MAP_BNCL, false);
    FS::Cache::loadFile(FILE_MAP_BNBL, false);
    tiles = FS::Cache::loadFile(FILE_MAP_BNCD, false);
    tilesSize = FS::getFileSize(FILE_MAP_BNCD);
    palettes = FS::Cache::loadFile(FILE_MAP_PALETTES, false);
    palettesSize = FS::getFileSize(FILE_MAP_PALETTES);
}

void BottomScreen::loadOptionsGraphics()
{
    FS::Cache::loadFile(FILE_OPTIONS_BNCL, false);
    FS::Cache::loadFile(FILE_OPTIONS_BNBL, false);
    optionsTiles = FS::Cache::loadFile(FILE_OPTIONS_TILES, true);
    optionsTilesSize = FS::getDecompressedFileSize(FILE_OPTIONS_TILES);
    optionsPalettes = FS::Cache::loadFile(FILE_OPTIONS_PALETTES, true);
    optionsPalettesSize = FS::getDecompressedFileSize(FILE_OPTIONS_PALETTES);
}

void BottomScreen::loadStageGraphics()
{
    FS::Cache::loadFile(FILE_STAGE_BNCL, false);
    FS::Cache::loadFile(FILE_STAGE_BNBL, false);
    tiles = FS::Cache::loadFile(FILE_STAGE_TILES, true);
    tilesSize = FS::getDecompressedFileSize(FILE_STAGE_TILES);
    palettes = FS::Cache::loadFile(FILE_STAGE_PALETTES, true);
    palettesSize = FS::getDecompressedFileSize(FILE_STAGE_PALETTES);
}

void BottomScreen::loadForMap()
{
    loadMapGraphics();
    loadOptionsGraphics();
}

void BottomScreen::loadForStage()
{
    loadStageGraphics();
    loadOptionsGraphics();
}

void BottomScreen::loadSwappedPalettes()
{
    swappedPalettes = FS::Cache::loadFile(FILE_STAGE_SWAPPED_PALETTES, true);
    swappedPalettesSize = FS::getDecompressedFileSize(FILE_STAGE_SWAPPED_PALETTES);
}

void BottomScreen::loadMenuPictures()
{
    FS::loadFileLZ77(FILE_MENU_PICTURES_TILES, (void*)(GXS_VRAM_OBJ + MENU_PICTURES_TILE * TILE_SIZE));
    FS::loadFileLZ77(FILE_MENU_PICTURES_PALETTE, (void*)(GXS_OBJ_PLTT + MENU_PICTURES_PALETTE * PALETTE_SIZE));
}

void BottomScreen::loadMenuBackground()
{
    G2S_SetBG2Control(GX_BGCNT(0, 0, 15, 1, 0));
    FS::loadFileLZ77(FILE_MENU_BACKGROUND_TILES, G2S_GetBG2CharPtr());
    FS::loadFileLZ77(FILE_MENU_BACKGROUND_SCREEN, G2S_GetBG2ScrPtr());
    FS::loadFileLZ77(FILE_MENU_BACKGROUND_PALETTE, (void*)(GXS_PLTT + MENU_BACKGROUND_PALETTE * PALETTE_SIZE));
}

void BottomScreen::renderHUD(s32 playerID)
{
    hud.render(playerID);
}

void BottomScreen::render()
{
    static Function functions[PAGE_COUNT] = {
        &BottomScreen::renderHUD,
        &BottomScreen::renderHUD,
        &BottomScreen::renderOptions,
        &BottomScreen::renderOptions,
        &BottomScreen::renderOptions,
        &BottomScreen::renderOptions,
        &BottomScreen::renderOptions,
        &BottomScreen::renderOptions,
        &BottomScreen::renderOptions,
        &BottomScreen::renderHUD,
        &BottomScreen::renderHUD
    };
    for (s32 i = 0; i < getScreenCount(); i++)
        (this->*functions[pages[i]])(i);
}

void BottomScreen::updateHUD(s32 playerID)
{
    if (!Stage::paused || hud.state[playerID] != StageHUD::PLAYING)
        hud.update(playerID);
}

void BottomScreen::update()
{
    static Function functions[] = { &BottomScreen::updateHUD };
    static Function pausedFunctions[PAGE_COUNT - 1] = {
        &BottomScreen::slideOut,
        &BottomScreen::loadOptions,
        &BottomScreen::slideIn,
        &BottomScreen::updateOptions,
        &BottomScreen::slideOut,
        &BottomScreen::slideOut,
        &BottomScreen::slideOut,
        &BottomScreen::slideOut,
        &BottomScreen::restoreHUD,
        &BottomScreen::slideIn
    };
    for (s32 i = 0; i < getScreenCount(); i++) {
        if (!Stage::paused) {
            (this->*functions[pages[i]])(i);
        } else if (pages[i] != PAGE_STAGE) {
            (this->*pausedFunctions[pages[i] - 1])(i);
            hud.loadItemPalettes();
        }
    }
}

void BottomScreen::createHUD(s32 playerID)
{
    hud.create(playerID);
}

void BottomScreen::create()
{
    GX_SetBankForSubBG(GX_VRAM_H);
    GX_SetBankForSubOBJ(GX_VRAM_I);
    GXS_SetGraphicsMode(0);
    GXS_SetVisiblePlane(GX_PLANE_ALL);
    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG3Priority(3);
    G2S_BG0Mosaic(false);
    G2S_BG1Mosaic(false);
    G2S_BG2Mosaic(false);
    G2S_BG3Mosaic(false);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG1Offset(0, 0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG3Offset(0, 0);
    for (s32 i = 0; i < getScreenCount(); i++) {
        pages[i] = PAGE_STAGE;
        createHUD(i);
    }
    OptionsMenu::step = OptionsMenu::CLOSED;
    OptionsMenu::hudX = 0;
}

BottomScreen::~BottomScreen()
{
}

BottomScreen::BottomScreen()
{
}

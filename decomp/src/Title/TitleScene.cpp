// ov009
#include "Title/TitleScene.hpp"
#include "Game/BottomScreen.hpp"
#include "Game/Game.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/Font.hpp"
#include "Graphics/UI.hpp"
#include "Net/Net.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/App.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Touch.hpp"
#ifdef NSMB_PC
#include "PC/TitleRows.hpp"
#endif

enum File {                                 // UI_O_menu_title
    FILE_TOUCH_BOXES = 0x7A0,
    FILE_LAYOUT,
    FILE_TILES = 0x7A4,
    FILE_PALETTES = 0x779
};

#define OAM_SIZE 0x400
#define RESET_FROM_MINIGAMES 2

const ObjectProfile TitleScene::profile = { TitleScene::construct, SCENE_TITLE, 12 };

// For the opening.
const s32 TitleScene::soundGroups[2] = { GROUP_TITLE_SE, SOUND_GROUP_COUNT };
const s32 TitleScene::music[3] = { BGM_OPENING_DEMO1, BGM_OPENING_DEMO2, BGM_COUNT };

bool TitleScene::isAnyFileSaved()
{
    for (s32 i = 0; i < SAVE_FILE_COUNT; i++) {
        if (isFileSaved(i))
            return true;
    }
    return false;
}

bool TitleScene::isBackTouched()
{
    Touch::Area areas[] = { { 0, 224, 160, 255, 191 }, { -1, 0, 0, 0, 0 } };
    return Touch::findArea(areas, Touch::playerX[0], Touch::playerY[0]) != -1;
}

static inline void reset(TitleScene::Offset& offset)
{
    offset.x = 0;
    offset.y = 0;
    offset.unk8 = 0;
    offset.speed = 0;
}

void TitleScene::resetOffsets()
{
    for (s32 i = 0; i < SAVE_FILE_COUNT; i++)
        reset(files[i]);
    for (s32 i = 0; i < UNKNOWN_COUNT; i++) {
        reset(unk124[i]);
        reset(unk144[i]);
    }
}

void TitleScene::readFiles()
{
    Save::readFileSummaries(summaries);
}

// For what the player just did in a menu.
void TitleScene::playSounds(u8 oldState, u8 newState, u8 oldSelection, u8 newSelection, s8 buttonFrames)
{
    if (newState != oldState) {
        buttonTimer = buttonFrames;
        SND::playSFX(goingBack ? SFX_BACK : SFX_ACCEPT, NULL);
    } else if (newSelection != oldSelection) {
        SND::playSFX(SFX_CURSOR, NULL);
    }
}

s32 TitleScene::onUpdate()
{
    static StateFunction functions[MENU_COUNT] = {
        &TitleScene::updateMainMenu,
        &TitleScene::updateFileSelect,
        &TitleScene::updateCopyMenu,
        &TitleScene::updateEraseMenu,
        &TitleScene::updateOptions
    };
    if (settings == SETTINGS_TITLE) {
        Touch::updatePlayers();
        if (!stopped)
            (this->*functions[menu])();
    }
#ifdef NSMB_PC
    PC_shared.values[PC_OUT_TITLE_MENU] = 0x10000 | state << 8 | menu;
#endif
    demo.update();
    return true;
}

void TitleScene::loadMainMenu()
{
    MIi_CpuClearFast(GX_LCD_HEIGHT, (void*)GXS_OAM, OAM_SIZE);      // all sprites below the screen
    BNBL* boxes = (BNBL*)FS::Cache::loadFile(FILE_TOUCH_BOXES, false);
    UI::initSub(NULL, (BNCL*)FS::Cache::loadFile(FILE_LAYOUT, false), boxes);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    FS::loadFileLZ77(FILE_TILES, (void*)GXS_VRAM_OBJ);
    FS::loadFileLZ77(FILE_PALETTES, (void*)GXS_OBJ_PLTT);
}

void TitleScene::onCleanupResources()
{
    demo.enableFading();
}

s32 TitleScene::onDestroy()
{
    if (settings == SETTINGS_TITLE)
        text.unloadFile();
    demo.destroy();
#ifdef NSMB_PC
    PC_shared.values[PC_OUT_TITLE_MENU] = 0;
#endif
    return true;
}

s32 TitleScene::onCreate()
{
    Net::setDefaultHandlers();
    Net::stopConnection();
    GX_SetVisiblePlane(GX_PLANE_NONE);
    demo.create(this);
    if (settings == SETTINGS_OPENING) {
        Game::fader.disableSubScreenFading();
        SND::loadSoundLists((s32*)music, (s32*)soundGroups);
        SND::playBGM(BGM_OPENING_DEMO1, false);
        return true;
    }

    GXS_SetGraphicsMode(0);
    GX_SetBankForSubBG(GX_VRAM_H);
    GX_SetBankForSubOBJ(GX_VRAM_I);
    loadMainMenu();
    BottomScreen::loadMenuBackground();
    BottomScreen::loadMenuPictures();
    u16 black = 0;
    GXS_LoadBGPltt(&black, 0, sizeof(black));
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG1Offset(0, 0);
    G2S_SetBG2Offset(0, 0);
    G2S_BG1Mosaic(false);
    G2S_BG2Mosaic(false);
    GXS_SetVisiblePlane(GX_PLANE_BG2 | GX_PLANE_OBJ);

    stopped = false;
    menu = MAIN_MENU;
    state = MAIN_LOADING;
    filesStay = false;
    buttonTimer = 0;
    fileSelection = 0;
    controls = Game::controls[0];
    soundMode = Save::optionSave.soundMode;
    goingBack = false;
    backHighlighted = false;
    arrowShown = false;
    arrowPalette = 0;
    menuChosen = false;
    messageY = 0;
    backY = 0;
    backDepth = 0;
    for (s32 i = 0; i < ITEM_COUNT; i++)
        reset(menuButtons[i]);

    if (previousSceneID == SCENE_VS_CONNECT || previousSceneID == SCENE_VS_RESULT)
        menuSelection = ITEM_MARIO_VS_LUIGI;
    else if (APP_GET_RESET_PARAM(OS_GetResetParameter()) == RESET_FROM_MINIGAMES && previousSceneID == SCENE_NONE)
        menuSelection = ITEM_MINIGAMES;
    else
        menuSelection = ITEM_MARIO_GAME;
    if (Game::vsMode >= Game::VS_ONE_CARD)
        Game::vsMode = Game::VS_TWO_CARDS;
    text.loadFile(Font::SCRIPT_DATA);
    Game::luigiMode = false;
    SND::Internal::setLuigiSounds(false);
    SND::loadSounds(BGM_SELECT, GROUP_TITLE_SE);
    SND::playBGM(BGM_SELECT, false);
#ifdef NSMB_PC
    if (PC_hasTitleRows() && menuSelection != ITEM_MARIO_GAME) {
        // Back to the file select, from where the player went there.
        readFiles();
        loadFileSelect();
        menu = FILE_SELECT;
        state = FILES_BEGIN;
        fileSelection = menuSelection == ITEM_MINIGAMES ? PC_SELECT_MINIGAMES : PC_SELECT_MARIO_VS_LUIGI;
    }
#endif
    return true;
}

TitleScene::~TitleScene()
{
}

TitleScene::TitleScene()
{
}

Object* TitleScene::construct()
{
    return new TitleScene;
}

#include "Minigame/MultiBootScene.hpp"
#include "Game/Game.hpp"
#include "Graphics/TileText.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Files.hpp"
#include "Minigame/Message.hpp"
#include "Minigame/Multiplayer.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/ResultScene.hpp"
#include "Net/Net.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"

u16 Minigame::archiveScene = 385;
u16 Minigame::mountedArchiveScene = 385;


namespace Minigame {

#define FILE_TITLE_SCREEN 0xC806            // backgrounds of the upper screen
#define FILE_TITLE_BOX_SCREEN 0xC804
#define FILE_PATTERN_SCREEN 0xC807
#define FILE_SPRITE_PALETTE 0xC80A
#define FILE_SPRITE_TILES 0xC80E
#define PLTT_SIZE 0x200

#define MESSAGE_PREPARING 0x97
#define MESSAGE_LOADING 0x98
#define MESSAGE_FRAMES 180

#define SCROLL_SPEED FX32(0.5)
#define ICON_COUNT 4
#define ICON_SPEED FX32(32)
#define ICON_JOIN_FRAMES 180

#define CONNECT_TIMEOUT (15 * 60)           // frames
#define LOAD_TIMEOUT (90 * 60)
#define OTHERS_TIMEOUT 60
#define TASK_TIMEOUT 90                     // seconds

void resetArchiveScenes()
{
    archiveScene = SCENE_NONE;
    mountedArchiveScene = SCENE_NONE;
}

s32 MultiBootScene::onDestroy()
{
    if (icons != NULL) {
        delete[] icons;
        icons = NULL;
    }
    Minigame::clearUnusedResults();
    resetArchiveScenes();
    setSoundMode(0);
    return 1;
}

s32 MultiBootScene::onRender()
{
    if (icons != NULL && iconsReady) {
        for (s32 i = 0; i < ICON_COUNT; i++)
            icons[i].draw();
    }
    if (messageTimer != 0 && step > CONNECTING) {
        messageTimer--;
        if (messageTimer == 0)
            TileText::drawMessage(MESSAGE_LOADING, 0, 0, true, 0);
    }
    return 1;
}

inline void MultiBootScene::updateIcons()
{
    if (icons == NULL) {
        if (isLoaded()) {
            icons = new PlayerIcon[ICON_COUNT];
            for (s32 i = 0; i < ICON_COUNT; i++)
                icons[i].setup(i);
            iconsReady = true;
        }
        return;
    }
    for (s32 i = 0; i < ICON_COUNT; i++)
        icons[i].update();
    if (!iconsReady)
        return;
    iconTimer++;
    if (iconCount >= Net::connectedConsoleCount)
        return;
    if (iconTimer == 1) {
        icons[Net::localAid].slideTo(Vec2(FX32(128), FX32(96)), ICON_SPEED);
    } else if (iconTimer == ICON_JOIN_FRAMES) {
        iconCount = Net::connectedConsoleCount;
        for (s32 i = 0; i < iconCount; i++) {
            icons[i].join();
            icons[i].markLocalPlayer();
        }
    }
}

s32 MultiBootScene::onUpdate()
{
    scrollX += SCROLL_SPEED;
    bg1X = scrollX >> 12 & 0x1FF;
    updateIcons();
    switch (step) {
    case CONNECTING:
        if (Net::isTransferStable()) {
            Net::scheduleTask(loadMultiBoot, NULL, TASK_TIMEOUT, Net::FAST_TRANSFER_UNORDERED);
            step = LOADING;
        } else {
            timer++;
            if (timer >= CONNECT_TIMEOUT)
                Net::signalTimeout();
        }
        break;
    case LOADING:
        if (Net::isTaskDone(NET_TASK_ALL)) {
            Net::setMarker(0);
            step = WAITING_FOR_OTHERS;
            timer = OTHERS_TIMEOUT;
        } else {
            timer++;
            if (timer >= LOAD_TIMEOUT)
                Net::signalTimeout();
        }
        break;
    case WAITING_FOR_OTHERS:
        if (Net::checkMarker(0)) {
            Net::clearMarker(0);
            Net::syncRandomFast();
            Net::scheduleTask(loadMenuSounds, NULL, TASK_TIMEOUT, Net::FAST_TRANSFER_ORDERED);
            lobbyScene = SCENE_MULTIPLAYER_MENU;
            step = LEAVING;
        } else {
            timer--;
            if (timer == 0)
                Net::signalTimeout();
        }
        break;
    case LEAVING:
        switchScene(lobbyScene, 0, GX_COLOR_WHITE);
        step = DONE;
        break;
    }
    return 1;
}

// For both screens' BG3.
static inline void loadPattern()
{
    void* file = FS::loadExtFile(FILE_MINIGAME_MENU_TILES);
    u32 size = MI_GetUncompressedSize(file);
    MI_UncompressLZ16(file, G2_GetBG3CharPtr());
    void* subTiles = G2S_GetBG3CharPtr();
    MIi_CpuCopyFast(G2_GetBG3CharPtr(), subTiles, size);
    FS::unloadFile(file);
}

static inline void loadPatternScreen()
{
    void* file = FS::loadExtFile(FILE_PATTERN_SCREEN);
    u32 size = MI_GetUncompressedSize(file);
    MI_UncompressLZ16(file, G2_GetBG3ScrPtr());
    void* subScreen = G2S_GetBG3ScrPtr();
    MIi_CpuCopyFast(G2_GetBG3ScrPtr(), subScreen, size);
    FS::unloadFile(file);
}

s32 MultiBootScene::onCreate()
{
    disableVRAMBanks();
    GX_SetBankForBG(GX_VRAM_A);
    GX_SetBankForOBJ(GX_VRAM_B);
    GX_SetBankForSubBG(GX_VRAM_C);
    GX_SetBankForSubOBJ(GX_VRAM_D);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(0);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_SetDispSelect(true);
    G2_SetBG0Control(GX_BGCNT(0, 0, 4, 6, 0));
    G2_SetBG1Control(GX_BGCNT(0, 0, 2, 2, 0));
    G2_SetBG2Control(GX_BGCNT(0, 0, 1, 2, 0));
    G2_SetBG3Control(GX_BGCNT(0, 0, 0, 2, 0));
    G2S_SetBG3Control(GX_BGCNT(0, 0, 1, 2, 0));

    loadPattern();
    void* palette = FS::loadExtFile(FILE_MINIGAME_MENU_PALETTE);
    GX_LoadBGPltt(palette, 0, PLTT_SIZE);
    GXS_LoadBGPltt(palette, 0, PLTT_SIZE);
    FS::unloadFile(palette);
    FS::loadFileLZ77(FILE_TITLE_SCREEN, G2_GetBG1ScrPtr());
    FS::loadFileLZ77(FILE_TITLE_BOX_SCREEN, G2_GetBG2ScrPtr());
    loadPatternScreen();
    FS::loadFileLZ77(FILE_SPRITE_TILES, (void*)GXS_VRAM_OBJ);
    palette = FS::loadExtFile(FILE_SPRITE_PALETTE);
    GXS_LoadOBJPltt(palette, 0, PLTT_SIZE);
    FS::unloadFile(palette);

    G2_SetBG1Priority(0);               // BG0 was probably meant
    G2_SetBG1Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(3);
    setBG0Offset(0, 0);
    setBG1Offset(0, 0);
    setBG2Offset(0, 0);
    setBG3Offset(0, 0);
    visiblePlanes = GX_PLANE_ALL;
    wifiIconOBJIndex = 0x3DE;
    G2S_SetBG3Priority(3);
    setSubBG3Offset(0, 0);
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;
    GX_SetPower(GX_POWER_ALL_2D3D);
    GX_DispOn();
    GXS_DispOn();

    setNetHandlers();
    startChildScan();
    step = CONNECTING;
    defaultFader.color = GX_COLOR_WHITE;
    TileText::initialize();
    u8* tiles = (u8*)G2_GetBG0CharPtr();
    TileText::setupScreen(tiles, 0, 15, (u16*)G2_GetBG0ScrPtr(), 19 * 32 + 4, 24, 4);
    TileText::drawMessage(MESSAGE_PREPARING, 0, 0, true, 0);
    messageTimer = MESSAGE_FRAMES;
    timer = 0;
    icons = NULL;
    scrollX = 0;
    iconTimer = 0;
    iconCount = 0;
    iconsReady = false;
    Game::setFrameLength(1);
    return 1;
}

void loadMultiBoot(void*)
{
    load(NULL);
    Minigame::setPlayMode(2);
    loadMultiBootOverlays(NULL);
}

}

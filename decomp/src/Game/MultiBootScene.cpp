#include "Game/MultiBootScene.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/SceneOverlay.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/MenuText.hpp"
#include "Nitro/Gx.hpp"
#include "Sound/SND.hpp"
#include "System/App.hpp"
#include "System/FS.hpp"
#include "VS/VSStage.hpp"

#define CONNECT_TIMEOUT (15 * 60)           // frames
#define TOTAL_TIMEOUT (90 * 60)
#define TASK_TIMEOUT 90                     // seconds



u8 vsCharacters[2];
BOOL MultiBootScene::animate = true;

MultiBootScene::~MultiBootScene()
{
}

// Both consoles take the options of the first one.
void MultiBootScene::receiveOptions(s32 consoleID)
{
    if (consoleID == 0) {
        const Options* options = (const Options*)optionsBuffer.buffers[consoleID];
        Game::controls[0] = options->controls;
        Game::controls[1] = options->controls;
        Game::setSoundMode((OptionSave::Sound)options->soundMode);
    }
    receivedMask |= 1 << consoleID;
}

s32 MultiBootScene::onDestroy()
{
    return 1;
}

s32 MultiBootScene::onRender()
{
    animation.draw();
    return 1;
}

inline bool MultiBootScene::allOptionsReceived() const
{
    for (s32 i = 0; i < 2; i++) {
        if (!(receivedMask & 1 << i))
            return false;
    }
    return true;
}

s32 MultiBootScene::onUpdate()
{
    if (animate)
        animation.update();

    switch (step) {
    case CONNECTING:
        if (Net::isTransferStable()) {
            Net::scheduleTask(load, NULL, TASK_TIMEOUT, Net::FAST_TRANSFER_UNORDERED);
            step = LOADING;
            timer = 0;
        } else {
            timer++;
            if (timer >= CONNECT_TIMEOUT)
                Net::signalTimeout();
        }
        break;
    case LOADING:
        if (!Net::isTaskDone(NET_TASK_ALL))
            break;
        step = SENDING_OPTIONS;
    case SENDING_OPTIONS: {
        u8 options[sizeof(Options)];        // not set: nobody looks at this console's
        if (optionsBuffer.send(options))
            step = AWAITING_OPTIONS;
        break;
    }
    case AWAITING_OPTIONS:
        if (allOptionsReceived()) {
            Net::setMarker(0);
            step = AWAITING_OTHER;
        }
        break;
    case AWAITING_OTHER:
        if (Net::checkMarker(0)) {
            Net::clearMarker(0);
            Net::syncRandomFast();
            Entrance::resetVSMusic();
            MBUserInfo& user = Net::getConsoleGameInfo(0)->user;
            otherPlayerName.stringifyOtherName(user.name, user.nameLength);
            Game::fader.unk5C4 = 0;
            Game::fader.targetBrightness = -16;
            switchScene(SCENE_VS_MENU, 0);
            step = DONE;
        }
        break;
    }

    if (step >= LOADING && step < DONE) {
        timer++;
        if (timer >= TOTAL_TIMEOUT)
            Net::signalTimeout();
    }
    return 1;
}

s32 MultiBootScene::onCreate()
{
    u16 backdrop = 0;
    Game::fader.setupSceneFading(Fader::FADE_ONLY, true, false);
    GX_LoadBGPltt(&backdrop, 0, sizeof(backdrop));
    softResetEnabled = false;
    setupScreens();
    Net::setDefaultHandlers();
    Net::startChildScan();
    step = CONNECTING;
    Game::setFrameLength(1);
    timer = 0;
    Game::fader.setDark();
    Game::vsMode = Game::VS_ONE_CARD;
    optionsBuffer.create(sizeof(Options), onOptionsReceived, this);
    receivedMask = 0;
    FS::setReadModeFast();
    return 1;
}

void MultiBootScene::setupScreens()
{
    disableVRAMBanks();
    GX_SetBankForOBJ(GX_VRAM_A);
    GX_SetBankForSubBG(GX_VRAM_H);
    GX_SetBankForSubOBJ(GX_VRAM_I);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 5, GX_BG0_AS_3D);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(1);
    GX_SetDispSelect(true);
    G2_SetBG0Control(GX_BGCNT(0, 0, 4, 6, 0));
    G2_SetBG1Control(GX_BGCNT(1, 0, 2, 2, 0));
    G2_SetBG2Control(GX_BGCNT(0, 0, 1, 2, 0));
    G2_SetBG3Control(GX_BGCNT(0, 0, 0, 2, 0));
    G2_SetBG1Priority(0);                   // BG0 was probably meant
    G2_SetBG1Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(3);
    G2_SetBG0Offset(0, 0);
    G2_SetBG1Offset(0, 0);
    G2_SetBG2Offset(0, 0);
    G2_SetBG3Offset(0, 0);
    GX_SetVisiblePlane(GX_PLANE_NONE);
    Game::visiblePlaneMain = GX_PLANE_OBJ;
    GX_SetPower(GX_POWER_ALL_2D3D);
    GX_DispOn();
    GXS_DispOn();
    wifiIconOBJIndex = 0x3DE;
    if (Net::multiBootDownloadParam.character == LUIGI) {
        vsCharacters[0] = LUIGI;
        vsCharacters[1] = MARIO;
    } else {
        vsCharacters[0] = MARIO;
        vsCharacters[1] = LUIGI;
    }
    animation.create();
}

void MultiBootScene::onOptionsReceived(u16 consoleID, void* scene)
{
    ((MultiBootScene*)scene)->receiveOptions(consoleID);
}

void MultiBootScene::load(void*)
{
    App::initBoot();
    loadFiles();
    VSStage::filesLoaded = true;
}

void MultiBootScene::loadFiles()
{
    FS::Archive::mountFront(FS::Archive::ARCHIVE_MENU_TITLE, NULL);
    FS::Archive::mountFront(FS::Archive::ARCHIVE_INIT, NULL);
    FS::Overlay::load(OVERLAY_PLAYER);
    FS::Overlay::load(OVERLAY_STAGE_COMMON);
    FS::Overlay::load(OVERLAY_STAGE_VS);
    VSStage::loadFiles();
    SND::useDefaultArchive();
    SND::loadVSSoundEffects();
    FS::Archive::unmount(FS::Archive::ARCHIVE_INIT);
}

Object* createMultiBootScene()
{
    return new MultiBootScene;
}

ObjectProfile multiBootSceneProfile = { createMultiBootScene, SCENE_MULTIBOOT_CHILD, 8 };

// ov130
#include "Minigame/LobbyScene.hpp"
#include "Game/Game.hpp"
#include "Graphics/TileText.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/MenuScreen.hpp"
#include "Minigame/MenuSprites.hpp"
#include "Minigame/Message.hpp"
#include "Minigame/MessageIDs.hpp"
#include "Minigame/MultiBootScene.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/ResultScene.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Net/Wifi.hpp"
#include "System/FS.hpp"
#include "System/SoftReset.hpp"
#ifdef NSMB_PC
#include "PC/Link.hpp"
#endif

namespace Minigame {

#define FILE_NAMES_SCREEN 0xD500            // of the archive mg_entry: a line for each player

#define ICON_COUNT 4
#define PARENT_COUNT 4
#define HIDDEN_Y 208
#define PARENT_SPEED FX32(16)
#define START_SPEED FX32(24)
#define ICON_SPEED FX32(32)
#define SCROLL_SPEED FX32(0.5)

#define NAME_PLANES (GX_PLANE_BG0 | GX_PLANE_BG2)       // of the lower screen: the players' names in their lines
#define MUSIC_FADE_FRAMES 30
#define ICON_JOIN_FRAMES 180
#define SHOW_PLAYERS_FRAMES 300
#define MESSAGE_FRAMES 180
#define SEND_TIMEOUT (30 * 60)              // frames
#define SYNC_TIMEOUT (15 * 60)
#define PLAYERS_TIMEOUT (90 * 60)
#define OTHERS_TIMEOUT 60

u8 parentButtonY[PARENT_COUNT + 1][PARENT_COUNT] = {      // for each number of parents
    { HIDDEN_Y, HIDDEN_Y, HIDDEN_Y, HIDDEN_Y },
    { 96, HIDDEN_Y, HIDDEN_Y, HIDDEN_Y },
    { 56, 128, HIDDEN_Y, HIDDEN_Y },
    { 40, 96, 152, HIDDEN_Y },
    { 24, 72, 120, 168 }
};
u16 lobbyScene = SCENE_TEST_MENU;
s16 startButtonX[] = { -128, 104 };       // hidden, shown

LobbyScene::~LobbyScene()
{
}

void ParentButton::hide()
{
    pressed = false;
    enable();
    slide(0, -1);
}

void ParentButton::slide(s32 count, s32 place)
{
    if (place < 0)
        place = index;
    slideTo(Vec2(FX32(128), parentButtonY[count][place] << 12), PARENT_SPEED);
}

void ParentButton::draw()
{
    drawBottomPicture(menuSprites[picture + pressed], x, y);
}

void ParentButton::setup(s32 index)
{
    SlidingSprite::setup(ON_TOUCH, 128, HIDDEN_Y, 56, 16);
    this->index = index;
    picture = MENU_NAME_BOXES + index * 2;
}

ParentButton::~ParentButton()
{
}

ParentButton::ParentButton()
{
}

void StartGameButton::slide(bool shown)
{
    slideTo(Vec2(startButtonX[shown] << 12, FX32(160)), START_SPEED);
}

bool StartGameButton::isPressed(s32 console)
{
    bool touched = isTouched(console);
    if (touched) {
        togglePressed();
        enabled = false;
        Sound::playSFX(Sound::SFX_BTL_TOP_START_BUT);
    }
    return touched;
}

void StartGameButton::draw()
{
    if (Wifi::isParent())
        drawBottomPicture(menuSprites[MENU_START_GAME + pressed], x, y);
}

void StartGameButton::update()
{
    SlidingSprite::update();
    bool wasSliding = isSliding();
    if (shown && Net::connectedConsoleCount > 1) {
        slide(true);
        if (!wasSliding && isSliding())
            Sound::playSFX(Sound::SFX_SYS_VSENTRY_APPENDED);
    } else {
        slide(false);
        if (!wasSliding && isSliding() && enabled)
            Sound::playSFX(Sound::SFX_SYS_VSENTRY_REMOVED);
    }
    if (!enabled && pressTimer == 0)
        shown = false;
}

void StartGameButton::setup()
{
    SlidingSprite::setup(ON_TOUCH, -128, 160, 96, 28);
    pressFrames = 30;
    shown = true;
}

StartGameButton::~StartGameButton()
{
}

StartGameButton::StartGameButton()
{
}

void LobbyScene::runWaitSound()
{
    waitSound = Sound::runSound(waitSound, Sound::SFX_ARCHIVE, Sound::SFX_BTL_DOWNLOADING, 0);
}

void LobbyScene::leave()
{
#ifdef NSMB_PC
    PC_message = 0;
#endif
    Net::stopConnection();
    step = DISCONNECTING;
}

void LobbyScene::chooseAgain()
{
    Net::stopConnection();
    Net::startFakeChild();
    showMessage(MESSAGE_CHOOSE_GROUP);
    for (s32 i = 0; i < PARENT_COUNT; i++)
        parentButtons[i].hide();
    chosenParent = 0;
    backButton.enable();
    step = CHOOSE_MULTIBOOT_PARENT;
    Sound::playSFX(Sound::SFX_SYS_TITLE_RETBUTTON);
    SoftReset::disabled = false;
}

void LobbyScene::showMessage(s16 messageID)
{
    u8* tiles = (u8*)G2_GetBG0CharPtr();
    TileText::setup(tiles, 0, 15, (u16*)G2_GetBG0ScrPtr(), SCREEN_ENTRY(4, 19), 24, 4);
    TileText::drawMessage(messageID, 0, 0, true, 0);
}

void LobbyScene::drawNames()
{
    u8* tiles = (u8*)G2S_GetBG0CharPtr();
    TileText::setup(tiles, 0, 15, (u16*)G2S_GetBG0ScrPtr(), 0, 32, 32);
    for (u16 i = 0; i < NET_CONSOLE_COUNT; i++)
        TileText::drawNickname(i, SCREEN_ENTRY(8, (i + 1) * 3), 16, true, 0);
}

s32 LobbyScene::onDestroy()
{
    switch (nextSceneID) {
    case SCENE_GROUP_MENU:
        if (archivesLoaded)
            FS::Archive::unloadMinigameArchives();
        break;
    case SCENE_MULTIPLAYER_MENU:
        clearUnusedResults();
        resetArchiveScenes();
        break;
    }
    FS::Archive::unmount(FS::Archive::ARCHIVE_MG_ENTRY);
    return 1;
}

s32 LobbyScene::onRender()
{
    startButton.show();
    backButton.show();
    for (s32 i = 0; i < PARENT_COUNT; i++)
        parentButtons[i].draw();
    if (iconsReady) {
        for (s32 i = 0; i < ICON_COUNT; i++)
            icons[i].draw();
    }
    return 1;
}

inline void LobbyScene::updateParents()
{
    if (backButton.isPressed(-1)) {
        leave();
        return;
    }

    s32 count = 0;
    for (s32 i = 0; i < PARENT_COUNT; i++) {
        MBUserInfo* parent = Net::getParentGameInfo(i);
        if (parent != NULL) {
            TileText::drawNicknameSprites((const Net::ConsoleInfo*)parent, TileText::SUB_SCREEN, i, false, 0);
            count++;
        }
    }
    if (chosenParent != count) {        // the number so far was probably meant
        s32 place = 0;
        for (s32 i = 0; i < PARENT_COUNT; i++) {
            if (Net::getParentGameInfo(i) != NULL) {
                parentButtons[i].slide(count, place);
                place++;
            } else {
                parentButtons[i].slide(count, count);
            }
        }
    }

    for (s32 i = 0; i < PARENT_COUNT; i++) {
#ifdef NSMB_PC
        if (!parentButtons[i].isTouched(-1) && !(PC_isOnline() && Net::getParentGameInfo(i) != NULL))   // (online the player chose a room)
            continue;
#else
        if (!parentButtons[i].isTouched(-1))
            continue;
#endif
        if (!Net::connectToParent((u8)i))
            return;
        showMessage(MESSAGE_WAIT_FOR_PLAYERS);
        parentButtons[i].press();
        parentButtons[i].enabled = false;
        chosenParent = i;
        for (s32 j = 0; j < PARENT_COUNT; j++) {
            if (j == i)
                parentButtons[j].slide(1, 0);
            else
                parentButtons[j].hide();
        }
        Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
        if (mode == FAKE_CHILD) {
            step = DOWNLOADING;
        } else {
            visiblePlanesSub |= NAME_PLANES;
            step = GATHERING;
#ifdef NSMB_PC
            parentButtons[i].slide(0, -1);      // (it would be over the names)
#endif
        }
        SoftReset::disabled = true;
        return;
    }
}

inline void LobbyScene::updateIcons()
{
    if (!iconsReady)
        return;
    iconTimer++;
    if (iconCount >= Net::connectedConsoleCount)
        return;
    if (iconTimer == 1) {
        icons[Net::localAid].slideTo(Vec2(FX32(128), FX32(96)), ICON_SPEED);
        TileText::drawNicknameSprites(Net::getConsoleGameInfo(Net::localAid), TileText::SUB_SCREEN, Net::localAid, false, 0);
    } else if (iconTimer == ICON_JOIN_FRAMES) {
        iconCount = Net::connectedConsoleCount;
        for (s32 i = 0; i < iconCount; i++) {
            icons[i].join();
            icons[i].markLocalPlayer();
        }
    }
}

s32 LobbyScene::onUpdate()
{
    scrollX += SCROLL_SPEED;
    bg1X = scrollX >> 12 & 0x1FF;
    startButton.advance();
    backButton.advance();
    for (s32 i = 0; i < PARENT_COUNT; i++)
        parentButtons[i].update();
    for (s32 i = 0; i < ICON_COUNT; i++)
        icons[i].update();

    switch (step) {
    case GATHERING: {
        drawNames();
        u8 count = Net::connectedConsoleCount;
        if (count == NET_CONSOLE_COUNT || (count > 1 && startButton.isPressed(0))) {
            if (mode == MULTIBOOT_PARENT) {
                Net::startMultiBootTransfer();
                step = SENDING_PROGRAM;
                timer = 0;
                SoftReset::disabled = true;
            } else {
                Net::acceptChildren();
                iconsReady = true;
                step = SHOWING_PLAYERS;
            }
            showMessage(MESSAGE_PREPARING_GAME);
#ifdef NSMB_PC
            PC_message = 0;
#endif
            startButton.enabled = false;
            backButton.enabled = false;
            backButton.shown = false;
            break;
        }
        if (Wifi::isParent())
            showMessage(count > 1 ? MESSAGE_ONE_ON_ONE_HINT : MESSAGE_WAIT_FOR_PARTICIPANTS);
        if (backButton.isPressed(0) || backButton.isPressed(-1) || (Net::errorState & Net::ERROR_CONNECTION_FAILED)) {
#ifndef NSMB_PC         // (it isn't looking for others anymore)
            if (mode == CHILD) {
                showMessage(MESSAGE_CHOOSE_GROUP);
                step = CHOOSE_PARENT;
                for (s32 i = 0; i < PARENT_COUNT; i++)
                    parentButtons[i].hide();
                backButton.enable();
                visiblePlanesSub &= ~NAME_PLANES;
            } else
#endif
            {
                leave();
            }
        }
        break;
    }
    case CHOOSE_PARENT:
    case CHOOSE_MULTIBOOT_PARENT:
        updateParents();
        break;
    case DOWNLOADING:
        if (Wifi::MB::isChildDownloadFailed()) {
            showMessage(MESSAGE_JOIN_FAILED);
            timer = MESSAGE_FRAMES;
            step = DOWNLOAD_FAILED;
        } else if (Net::connectionState != Net::NET_FAKE_CHILD_SCAN) {
            step = SYNCHRONIZING;
            timer = 0;
            showMessage(MESSAGE_PREPARING_GAME);
            backButton.shown = false;
            parentButtons[chosenParent].hide();
        } else if (!Wifi::MB::isChildReadyForBoot() && backButton.isPressed(-1)) {
            chooseAgain();
            backButton.pressed = false;
            backButton.togglePressed();
        }
        break;
    case DOWNLOAD_FAILED:
        timer--;
        if (timer == 0)
            chooseAgain();
        break;
    case SENDING_PROGRAM:
        runWaitSound();
        if (Net::connectionState != Net::NET_PARENT_MULTIBOOT) {
            step = SYNCHRONIZING;
            timer = 0;
            FS::Archive::loadMinigameArchives();
            archivesLoaded = true;
        } else {
            timer++;
            if (timer >= SEND_TIMEOUT)
                Net::signalTimeout();
        }
        break;
    case SYNCHRONIZING:
        runWaitSound();
        if (Net::isTransferStable()) {
            if (Wifi::isParent())
                Wifi::disableChildEntry();
            visiblePlanesSub &= ~NAME_PLANES;
            Net::revertFastTransfer(Net::FAST_TRANSFER_UNORDERED);
            step = SHOWING_PLAYERS;
            timer = 0;
            loadingMessagePending = true;
            iconsReady = true;
        } else {
            timer++;
            if (timer >= SYNC_TIMEOUT)
                Net::signalTimeout();
        }
        break;
    case SHOWING_PLAYERS:
        runWaitSound();
        if (iconTimer >= SHOW_PLAYERS_FRAMES && Net::isTransferStable()) {
            Sound::stopMusic(MUSIC_FADE_FRAMES);
            menuMusicPlaying = false;
            step = LOADING_SOUNDS;
            timer = MUSIC_FADE_FRAMES + 2;
        }
        break;
    case LOADING_SOUNDS:
        timer--;
        if (timer == 0) {
            Sound::restartOutputEffect();
            Sound::clearUnused();
            Sound::loadGroup(Sound::GROUP_MINIGAME);
            Net::setMarker(0);
            step = WAITING_FOR_OTHERS;
            timer = OTHERS_TIMEOUT;
        }
        break;
    case WAITING_FOR_OTHERS:
        if (Net::checkMarker(0)) {
            Net::clearMarker(0);
            Net::syncRandomFast();
            Net::revertFastTransfer(Net::FAST_TRANSFER_ORDERED);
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
    case DISCONNECTING:
        if (!Net::isConnected()) {
            switchScene(SCENE_GROUP_MENU, 0, 0);
            step = DONE;
        }
        break;
    case FAILED:
#ifdef NSMB_PC
        // There is no link to other consoles: the arrow leads back, as it does while the group waits.
        if (backButton.isPressed(-1)) {
            switchScene(SCENE_GROUP_MENU, 0, 0);
            step = DONE;
        }
#else
        if (currentFader->isFadedIn())
            Net::signalTimeout();
#endif
        break;
    }

    if (step == SHOWING_PLAYERS) {
        timer++;
        if (timer >= PLAYERS_TIMEOUT)
            Net::signalTimeout();
    }
    if (loadingMessagePending) {
        messageTimer--;
        if (messageTimer == 0) {
            showMessage(MESSAGE_LOADING_GAME);
            loadingMessagePending = false;
        }
    }
    updateIcons();
    return 1;
}

s32 LobbyScene::onCreate()
{
    BOOL started = true;
    mode = settings;
    switch (mode) {
    case MULTIBOOT_PARENT:
        started = startMultiBootParent();
        step = GATHERING;
        break;
    case FAKE_CHILD:
        started = startFakeChild();
        step = CHOOSE_MULTIBOOT_PARENT;
        break;
    }
#ifdef NSMB_PC
    // (elsewhere: a table of the switch's would move the data that save states have)
    PC_openLobby(this, started);
#endif
    if (!started)
        step = FAILED;
    FS::Archive::mountFront(FS::Archive::ARCHIVE_MG_ENTRY, NULL);
    if (mode == MULTIBOOT_PARENT) {     // it needs the memory for the program
        archivesLoaded = false;
    } else {
        FS::Archive::loadMinigameArchives();
        archivesLoaded = true;
    }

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
    G2S_SetBG0Control(GX_BGCNT(0, 0, 2, 4, 0));
    G2S_SetBG2Control(GX_BGCNT(0, 0, 0, 2, 0));
    G2S_SetBG3Control(GX_BGCNT(0, 0, 1, 2, 0));

    loadMenuTilesOnBoth();
    void* palette = FS::loadExtFile(FILE_MINIGAME_MENU_PALETTE);
    GX_LoadBGPltt(palette, 0, PALETTE_SIZE);
    GXS_LoadBGPltt(palette, 0, PALETTE_SIZE);
    FS::unloadFile(palette);
    FS::loadFileLZ77(FILE_MENU_TITLE_MESSAGE, G2_GetBG1ScrPtr());
    FS::loadFileLZ77(FILE_MENU_TITLE_BOX, G2_GetBG2ScrPtr());
    loadMenuPatternOnBoth();
    FS::loadFileLZ77(FILE_NAMES_SCREEN, G2S_GetBG2ScrPtr());
    loadSubMenuSprites();

    G2_SetBG1Priority(0);               // BG0 was probably meant
    G2_SetBG1Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(3);
    setBG0Offset(0, 0);
    setBG1Offset(0, 0);
    setBG2Offset(0, 0);
    setBG3Offset(0, 0);
    visiblePlanes = GX_PLANE_ALL;
    G2S_SetBG0Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG3Priority(3);
    setSubBG0Offset(0, 0);
    setSubBG2Offset(0, 0);
    setSubBG3Offset(0, 0);
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;
    switch (mode) {
    case MULTIBOOT_PARENT:
    case PARENT:
        visiblePlanesSub |= NAME_PLANES;
        break;
    }
    wifiIconOBJIndex = 0;

    u8* tiles = (u8*)G2S_GetBG0CharPtr();
    TileText::setupScreen(tiles, 0, 15, (u16*)G2S_GetBG0ScrPtr(), 0, 32, 32);
    tiles = (u8*)G2_GetBG0CharPtr();
    TileText::setupScreen(tiles, 0, 15, (u16*)G2_GetBG0ScrPtr(), 0, 32, 32);
    switch (mode) {
    case MULTIBOOT_PARENT:
    case PARENT:
        showMessage(MESSAGE_WAIT_FOR_PARTICIPANTS);
        break;
    default:
        showMessage(MESSAGE_CHOOSE_GROUP);
        break;
    }

    startButton.setup();
    backButton.setup(232, 170, true, false);
    backButton.shown = true;
    for (s32 i = 0; i < PARENT_COUNT; i++)
        parentButtons[i].setup(i);
    for (s32 i = 0; i < ICON_COUNT; i++)
        icons[i].setup(i);
    chosenParent = 0;
    scrollX = 0;
    loadingMessagePending = false;
    messageTimer = MESSAGE_FRAMES;
    iconTimer = 0;
    iconCount = 0;
    iconsReady = false;
    Game::setFrameLength(1);
    Sound::fadeMusic(70, FX32(-57));
    return 1;
}

Object* createLobbyScene()
{
    return new LobbyScene;
}

ObjectProfile lobbySceneProfile = { createLobbyScene, SCENE_LOBBY, SCENE_LOBBY };

}

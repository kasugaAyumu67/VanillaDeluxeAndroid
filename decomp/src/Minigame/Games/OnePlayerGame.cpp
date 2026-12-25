// ov128
#include "Minigame/OnePlayerGame.hpp"
#include "Game/Game.hpp"
#include "Game/VBlank.hpp"
#include "Graphics/TileText.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/MessageIDs.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/Spark.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define HINT_FRAMES 40                  // GameScene::frame counts up to it
#define PAUSE_HINT_BLINKS 4
#define PAUSE_HINT_BLINK_FRAMES 48
#define STAR_BLINK_FRAMES 60
#define PALETTE_SIZE 0x20

#define PAUSE_TILES_SIZE 0x1000
#define PAUSE_PALETTES_SIZE 0x1E0
#define PAUSE_SUB_PALETTES_SIZE 0x40
#define PAUSE_TITLE_FRAMES 50
#define PAUSE_TEXT_Y 200                // the message below the visible part, until the pause

OnePlayerGame* OnePlayerGame::current;
s16 firstUnk251E;

bool OnePlayerGame::isUnk2Set()
{
    return (u8)settings != 0;
}

void OnePlayerGame::leave()
{
    switchScene(SCENE_SINGLE_PLAYER_MENU, 0, 0);
}

bool OnePlayerGame::onVBlank()
{
    return !isPaused();
}

bool OnePlayerGame::commitFrame()
{
    if (pauseShown != isPaused()) {
        if (!isPaused())
            closePauseScreen();
        else if (isPaused() == 1 && !pauseShown)
            openPauseScreen();
        pauseShown = isPaused();
    }
    return true;
}

bool OnePlayerGame::endFrame()
{
    return true;
}

bool OnePlayerGame::beginFrame()
{
    return true;
}

s32 OnePlayerGame::getRecordKind()
{
    return current != NULL ? singleGame.recordKind : -1;
}

// ---------------------------------------------------------------- pause

extern const GXOamAttr* const pauseButtonPictures[4];       // see CommonPictures.cpp
extern const GXOamAttr pauseTitlePicture[];
extern const u16 pauseOBJPalette[];                         // these three stay in the ROM
extern const u16 pauseSubOBJPalette[];
extern const u8 pauseOBJTiles[];                            // compressed

s32 pauseTitleTimer;

static inline s16 getSize(s16 distance)
{
    return distance < 0 ? -distance : distance;
}

void OnePlayerGame::drawPause()
{
    const Vec2s* buttons[3] = { &pauseButtons[0], &pauseButtons[1], &pauseButtons[2] };
    for (s32 i = 0; i < 2; i++) {
        if (i == pauseButton)
            drawEachSprite(pauseButtonPictures[i * 2 + 1], buttons[i]->x, buttons[i]->y, NULL);
        else
            drawEachSprite(pauseButtonPictures[i * 2], buttons[i]->x, buttons[i]->y, NULL);
    }

    // The letters of "PAUSE" grow one after the other.
    const GXOamAttr* letter = pauseTitlePicture;
    s32 time = pauseTitleTimer >> 1;
    while (true) {
        fx32 scale;
        if (time >= 0 && time < 4)
            scale = FX32(1) - time * 0x100;
        else if (time >= 4 && time < 8)
            scale = FX32(1) - (8 - time) * 0x100;
        else
            scale = FX32(1);
        drawSprite(TOP_SCREEN, letter, 128, 96, OWN_PALETTE, OWN_PRIORITY, scale, 0);
        if (letter->attr3 == PICTURE_END)
            break;
        letter++;
        time -= 4;
    }
    if (--pauseTitleTimer < 0)
        pauseTitleTimer = PAUSE_TITLE_FRAMES;
}

void OnePlayerGame::updatePause()
{
    if (Input::getPressedKeys(Input::localConsoleID) & PAD_PLUS_KEY_MASK)
        Sound::playSFX(Sound::SFX_SYS_BUZZER);

    Math::step<s16>(pauseButtons[0].x, 128, 16);
    Math::step<s16>(pauseButtons[1].x, 128, 16);
    Math::step<s16>(pauseButtons[2].y, 144, 5);

    u32 console = Net::localAid;
    if (Touch::getFirstConsolePressed(&console) && pauseButton < 0) {
        Vec2s touch;
        touch.x = Touch::consoles[console].x;
        touch.y = Touch::consoles[console].y;
        Vec2s toContinue, toQuit, toThird;
        subtract(&toContinue, &touch, &pauseButtons[0]);
        subtract(&toQuit, &touch, &pauseButtons[1]);
        subtract(&toThird, &touch, &pauseButtons[2]);
        if (getSize(toContinue.x) < 96 && getSize(toContinue.y) < 24) {
            Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
            pauseButton = CONTINUE_BUTTON;
            pauseCloseDelay = 16;
        } else if (getSize(toQuit.x) < 64 && getSize(toQuit.y) < 19) {
            Sound::playSFX(Sound::SFX_SYS_TITLE_RETBUTTON);
            pauseButton = QUIT_PAUSE_BUTTON;
            pauseCloseDelay = 0;
        }
    }

    if (pauseButton < 0 || !Math::stepFx<fx32>(pauseCloseTime, FX32(16), FX32(1))
        || !Math::step<s16>(pauseCloseDelay, 0, 1))
        return;
    switch (pauseButton) {
    case CONTINUE_BUTTON:
        resume();
        break;
    case QUIT_PAUSE_BUTTON:
        setFader(&shapeFader);
        shapeFader.setShape(ShapeFader::PLAIN);
        leaveGame();
        if (!leaving) {
            Sound::stopGameSounds(60);
            leaving = true;
        }
        break;
    default:
        resume();
        break;
    }
}

void OnePlayerGame::closePauseScreen()
{
    visiblePlanes = 0;
    visiblePlanesSub = 0;
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    REG_POWCNT1 = (REG_POWCNT1 & ~0x8000) | mainScreen << 15;
    GX_SetVisibleWnd(visibleWindows);
    GXS_SetVisibleWnd(visibleWindowsSub);
    GX_SetBankForSubOBJ(subOBJBanks);
    GX_LoadOBJPltt(palette, PALETTE_SIZE, PAUSE_PALETTES_SIZE);
    GXS_LoadOBJPltt(paletteSub, 0, PAUSE_SUB_PALETTES_SIZE);
    MIi_CpuCopy32(tiles, (void*)GX_VRAM_OBJ, PAUSE_TILES_SIZE);
    visiblePlanes = planes;
    visiblePlanesSub = planesSub;
    GX_SetVisiblePlane(visiblePlanes);
    GXS_SetVisiblePlane(visiblePlanesSub);
}

void OnePlayerGame::resume()
{
    if (--pauseCount != 0)
        return;
    Sound::undimMusic();
    if (get3DMode() != NO_3D)
        enable3D();
}

void OnePlayerGame::openPauseScreen()
{
    if (get3DMode() != NO_3D)
        disable3D();
    mainScreen = GX_GetDispSelect();
    planes = visiblePlanes;
    planesSub = visiblePlanesSub;
    GX_SetDispSelect(true);
    visiblePlanes = 0;
    visiblePlanesSub = 0;
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    GX_SetVisibleWnd(0);
    GXS_SetVisibleWnd(0);
    subOBJBanks = GX_GetBankForSubOBJ();
    GX_SetBankForSubOBJ(GX_VRAM_I);
    MIi_CpuCopy32((void*)(GX_OBJ_PLTT + PALETTE_SIZE), palette, PAUSE_PALETTES_SIZE);
    MIi_CpuCopy32((void*)GXS_OBJ_PLTT, paletteSub, PAUSE_SUB_PALETTES_SIZE);
    GX_LoadOBJPltt(pauseOBJPalette, PALETTE_SIZE, 5 * PALETTE_SIZE);
    GXS_LoadOBJPltt(pauseSubOBJPalette, 0, PAUSE_SUB_PALETTES_SIZE);
    MIi_CpuClear16(0, (void*)GX_PLTT, 2);           // black behind it
    MIi_CpuClear16(0, (void*)GXS_PLTT, 2);
    MIi_CpuCopy32((void*)GX_VRAM_OBJ, tiles, PAUSE_TILES_SIZE);
    MI_UncompressLZ16(pauseOBJTiles, (void*)GX_VRAM_OBJ);
    Game::flushDataCache(tiles, PAUSE_TILES_SIZE);
    Game::flushDataCache(palette, sizeof(palette) + sizeof(paletteSub));
    visiblePlanes = GX_PLANE_BG1 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_OBJ;
}

void OnePlayerGame::pause()
{
    if (++pauseCount != 1)
        return;
    Sound::dimMusic();
    pauseButtons[0].x = -128;
    pauseButtons[0].y = 64;
    pauseButtons[1].x = 384;
    pauseButtons[1].y = 128;
    pauseButtons[2].x = 128;
    pauseButtons[2].y = 240;
    pauseHintVisible = false;
    pauseButton = NO_PAUSE_BUTTON;
    pauseCloseTime = 0;
}

s32 OnePlayerGame::isPaused()
{
    return pauseCount;
}

// ---------------------------------------------------------------- every frame

s32 OnePlayerGame::get3DMode()
{
    return NO_3D;
}

void OnePlayerGame::onCleanupResources()
{
}

s32 OnePlayerGame::onRender()
{
    return 1;
}

bool OnePlayerGame::preRender()
{
    if (!Scene::preRender())
        return false;
    if (isPaused()) {
        drawPause();
        return false;
    }
    if (!endSequence.stopped) {
        drawBanners();
        endSequence.draw();
    }
    drawSparks();
    drawPauseHint();
    return true;
}

s32 OnePlayerGame::onUpdate()
{
    return 1;
}

bool OnePlayerGame::preUpdate()
{
    if (!Scene::preUpdate())
        return false;

    if (currentFader->isFadedIn()
        && (Input::getFirstConsoleKeysPressed(NULL, PAD_BUTTON_START)
            || Input::getFirstConsoleKeysPressed(NULL, PAD_BUTTON_SELECT)
            || Input::getFirstConsoleKeysPressed(NULL, PAD_BUTTON_A)
            || Input::getFirstConsoleKeysPressed(NULL, PAD_BUTTON_B))) {
        if (isPaused()) {
            if (pauseButton < 0)
                resume();
        } else if (!Touch::getFirstConsoleDown(NULL) && !quitPressed) {
            pause();
        }
    }
    if (isPaused()) {
        updatePause();
        return false;
    }
    if (pauseShown)
        return false;

    if (!endSequence.stopped) {
        endSequence.update();
        updateBanners();
    }
    updateSparks();
    if (unk68 == 0 && !currentFader->isFadedIn())
        return false;
    Math::stepFx<s32>(shownCoins, coins, Game::vblanksPerFrame);
    if (++frame >= HINT_FRAMES)
        frame = 0;
    return true;
}

// ---------------------------------------------------------------- beginning and end

void OnePlayerGame::postDestroy(BaseReturnState state)
{
    if (state == STATE_SUCCESS) {
        saveResult();
        removeBanners(Banner::ALL_KINDS);
        if (pauseCount != 0) {
            Sound::undimMusic();
            Sound::stopMusic(1);
        }
        FS::Archive::unmountList(getGameProfile(id)->archives);
    }
    GameScene::postDestroy(state);
}

void OnePlayerGame::postCreate(BaseReturnState state)
{
    loadPauseText();
    startMusic();
    GameScene::postCreate(state);
}

bool OnePlayerGame::preCreate()
{
    if (!Scene::preCreate())
        return false;
    if (get3DMode() != NO_3D)
        enable3D();
    else
        disable3D();
    if (current != NULL)
        current->unkA4 = 0;
    stars = 0;
    mostStars = 0;
    newRecord = false;
    EndSequence::resetPositions();
    setupDisplay();
    setFader(&shapeFader);
    shapeFader.setShape(ShapeFader::STAR);
    visibleWindows = 0;
    visibleWindowsSub = 0;
    onDisplaySetup();
    wifiIconOBJIndex = 0x200;
    wifiIconOBJPalette = 14;
    return true;
}

void OnePlayerGame::startEndSequence(s32 step)
{
    if (current == NULL)
        return;
    current->endSequence.start(step);
    current->listTimer = 0;
}

void OnePlayerGame::drawPauseHint()
{
#ifdef NSMB_PC
    return;                             // the button on it isn't the one here
#endif
    if (!pauseHintVisible)
        return;
    if (pauseHintBlinks < PAUSE_HINT_BLINKS) {
        if (++pauseHintTimer >= PAUSE_HINT_BLINK_FRAMES) {
            pauseHintTimer = 0;
            pauseHintBlinks++;
        }
        if (pauseHintTimer >= PAUSE_HINT_BLINK_FRAMES / 2)
            return;
    }
    drawPictureOnUpper(pictures[PAUSE_HINT], 192, 176, OWN_PALETTE, OWN_PRIORITY);
}

static inline void loadCommonSprites()
{
    void* tiles = FS::loadExtFile(FILE_GAME_SPRITE_TILES);
    MI_UncompressLZ16(tiles, (void*)(GX_VRAM_OBJ + 0x4000));
    MI_UncompressLZ16(tiles, (void*)(GXS_VRAM_OBJ + 0x4000));
    FS::unloadFile(tiles);
    void* palette = FS::loadExtFile(FILE_GAME_SPRITE_PALETTE);
    Game::flushDataCache(palette, 8 * PALETTE_SIZE);
    GX_LoadOBJPltt(palette, 8 * PALETTE_SIZE, 8 * PALETTE_SIZE);
    GXS_LoadOBJPltt(palette, 8 * PALETTE_SIZE, 8 * PALETTE_SIZE);
    FS::unloadFile(palette);
}

void OnePlayerGame::setupDisplay()
{
    screenGap = 0;
    GXS_DispOn();
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(0);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetDispSelect(true);
    Minigame::disableVRAMBanks();
    resetBackgroundOffsets();
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_SetBankForBG(GX_VRAM_A | GX_VRAM_B);
    GX_SetBankForOBJ(GX_VRAM_E);
    visiblePlanes = GX_PLANE_OBJ;
    GX_SetBankForSubBG(GX_VRAM_C);
    GX_SetBankForSubOBJ(GX_VRAM_D);
    loadCommonSprites();
    visiblePlanesSub = GX_PLANE_OBJ;
    initBanners();
    removeBanners(Banner::ALL_KINDS);
    Game::setFrameLength(1);
}

void OnePlayerGame::loadPauseText()
{
    G2_SetBG1Priority(0);
    G2_SetBG1Control(GX_BGCNT(1, 0, 15, 0, 0));
    G2_BG1Mosaic(false);
    setBG1Offset(0, PAUSE_TEXT_Y);
    visiblePlanes &= ~GX_PLANE_BG1;
    MIi_CpuClearFast(0, G2_GetBG1CharPtr(), 0x20);
    MIi_CpuClearFast(0, G2_GetBG1ScrPtr(), 0x800);
    u8* textTiles = (u8*)G2_GetBG1CharPtr();
    TileText::setupScreen(textTiles, 0x80, 0, (u16*)((u8*)G2_GetBG1ScrPtr() + 0x800), 0x64, 24, 12);
    TileText::drawMessage(MESSAGE_PICTOCHAT, 0, 0, true, 0);
    MIi_CpuClear16(GX_COLOR_WHITE | 0x8000, (void*)(GX_PLTT + 15 * 2), 2);

    subOBJBanks = GX_GetBankForSubOBJ();
    GX_SetBankForSubOBJ(GX_VRAM_I);
    FS::loadFileLZ77(FILE_PAUSE_SIGNAL_TILES, (void*)GXS_VRAM_OBJ);
    Net::uploadSignalStrengthPalette(0xDE, wifiIconOBJPalette, false);
    GX_SetBankForSubOBJ(subOBJBanks);
}

void OnePlayerGame::onDisplaySetup()
{
}

void OnePlayerGame::onHighScore()
{
}

OnePlayerGame::~OnePlayerGame()
{
    current = NULL;
}

OnePlayerGame::OnePlayerGame()
{
    pauseCount = 0;
    pauseShown = false;
    unk24F0 = 0;
    leaving = false;
    current = this;
    score = singleGame.unk24;
    unk251E = firstUnk251E;
    settings &= 0xFFFF;
    shownStars = 0;
    starTimer = 0;
    if (id == SCENE_WANTED || id == SCENE_WHICH_WIGGLER)
        starFrames = STAR_BLINK_FRAMES;
    else
        starFrames = 2 * STAR_BLINK_FRAMES;
    listTimer = 0;
    points = 0;
    bestPoints = 0;
    listPoints = 0;
    rank = -1;
    setRecord(Save::readMGScore(getRecordID(), 0));
    FS::Archive::mountList(getGameProfile(id)->archives, false, NULL);
}

}

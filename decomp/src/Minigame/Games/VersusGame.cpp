// ov129
#include "Minigame/VersusGame.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Files.hpp"
#include "Minigame/MultiBootScene.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/Spark.hpp"
#include "Net/Net.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"

namespace Minigame {

#define SMALL_DIGIT_COUNT 6
#define MAX_SMALL_NUMBER 999999
#define MAX_LARGE_NUMBER 9999
#define SMALL_DIGIT_WIDTH 8
#define DIGIT_WIDTH 16
#define LARGE_DIGIT_WIDTH 32

#define HINT_FRAMES 40                  // GameScene::frame counts up to it
#define PALETTE_SIZE 0x20

VersusGame* VersusGame::current;
s32 VersusGame::playerOrder[] = { 0, 1, 2, 3 };

const s32 smallDigitValues[SMALL_DIGIT_COUNT] = { 1, 10, 100, 1000, 10000, 100000 };

void VersusGame::onDisplaySetup()
{
}

// ---------------------------------------------------------------- drawing

void VersusGame::drawSmallNumber(s32 x, s32 y, s32 number, s32 side, s32 priority, s32 align, s32 digits)
{
    if (number > MAX_SMALL_NUMBER)
        number = MAX_SMALL_NUMBER;

    s32 values[SMALL_DIGIT_COUNT];
    values[0] = number;
    for (s32 i = SMALL_DIGIT_COUNT - 1; i > 0; i--) {
        values[i] = 0;
        while (values[0] >= smallDigitValues[i]) {
            values[0] -= smallDigitValues[i];
            values[i]++;
        }
    }

    switch (digits) {
    case YELLOW_DIGITS:
        digits = WHITE_SMALL_DIGITS;
        break;
    case RED_DIGITS:
        digits = RED_SMALL_DIGITS;
        break;
    }

    s32 last = SMALL_DIGIT_COUNT - 1;
    while (last > 0 && values[last] == 0)
        last--;
    if (align == CENTERED)
        x -= last * (SMALL_DIGIT_WIDTH / 2);
    else if (align == RIGHT_ALIGNED)
        x -= last * SMALL_DIGIT_WIDTH;
    for (s32 i = last; i >= 0; i--) {
        drawSpriteOn(digitPictures[digits + values[i]], x, y, side, priority);
        x += SMALL_DIGIT_WIDTH;
    }
}

void VersusGame::drawLargeNumber(s32 x, s32 y, s32 number, s32 side, s32 priority, fx32 scale, u16 angle, s32 digits)
{
    if (number > MAX_LARGE_NUMBER)
        number = MAX_LARGE_NUMBER;
    s32 thousands = 0;
    s32 hundreds = 0;
    s32 tens = 0;
    while (number >= 1000) {
        number -= 1000;
        thousands++;
    }
    while (number >= 100) {
        number -= 100;
        hundreds++;
    }
    while (number >= 10) {
        number -= 10;
        tens++;
    }

    fx16 cos = FX_Cos(angle);
    fx16 sin = FX_Sin(angle);
    MtxFx22 matrix;
    matrix.m[0][1] = FX_Mul(sin, scale);
    matrix.m[0][0] = FX_Mul(cos, scale);
    matrix.m[1][0] = -matrix.m[0][1];
    matrix.m[1][1] = matrix.m[0][0];

    if (thousands != 0) {
        drawSpriteOn(digitPictures[thousands + digits], x - 3 * LARGE_DIGIT_WIDTH / 2, y, side, priority, &matrix);
        drawSpriteOn(digitPictures[hundreds + digits], x - LARGE_DIGIT_WIDTH / 2, y, side, priority, &matrix);
        drawSpriteOn(digitPictures[tens + digits], x + LARGE_DIGIT_WIDTH / 2, y, side, priority, &matrix);
        x += 3 * LARGE_DIGIT_WIDTH / 2;
    } else if (hundreds != 0) {
        drawSpriteOn(digitPictures[hundreds + digits], x - LARGE_DIGIT_WIDTH, y, side, priority, &matrix);
        drawSpriteOn(digitPictures[tens + digits], x, y, side, priority, &matrix);
        x += LARGE_DIGIT_WIDTH;
    } else if (tens != 0) {
        drawSpriteOn(digitPictures[tens + digits], x - LARGE_DIGIT_WIDTH / 2, y, side, priority, &matrix);
        x += LARGE_DIGIT_WIDTH / 2;
    }
    drawSpriteOn(digitPictures[number + digits], x, y, side, priority, &matrix);
}

void VersusGame::drawNumber(s32 x, s32 y, s32 number, s32 side, s32 priority, s32 align, s32 digits)
{
    s32 count = 0;
    for (u32 rest = number; rest != 0; rest /= 10)
        count++;

    s32 offset = 0;                     // of the last digit
    switch (align) {
    case CENTERED:
        offset = count * (DIGIT_WIDTH / 2) - DIGIT_WIDTH / 2;
        break;
    case RIGHT_ALIGNED:
        break;
    case LEFT_ALIGNED:
        offset = count * DIGIT_WIDTH - DIGIT_WIDTH;
        break;
    }
    if (number == 0) {
        drawSpriteOn(digitPictures[digits], x, y, side, priority);
        return;
    }
    for (; number > 0; number /= 10) {
        drawSpriteOn(digitPictures[digits + number % 10], x + offset, y, side, priority);
        offset -= DIGIT_WIDTH;
    }
}

void VersusGame::drawRound(s32 round, s32 x, s32 y, s32 side, s32 priority)
{
    s32 count = 3;
    switch (gameLevel) {
    case 1:
        count = 5;
        break;
    case 2:
        count = 7;
        break;
    }
    const GXOamAttr* picture;
    switch (count) {
    case 3:
        picture = roundPictures[0];
        break;
    case 5:
        picture = roundPictures[1];
        break;
    default:
        picture = roundPictures[2];
        break;
    }
    drawSmallNumber(x - 12, y + 7, round + 1, side, priority, CENTERED, YELLOW_SMALL_DIGITS);
    drawPictureOn(picture, x, y, side, priority);
}

void VersusGame::drawPlayerName(s32 player, s32 x, s32 y, s32 side, s32 priority)
{
    drawPictureOn(playerNamePictures[player], x, y, side, priority);
}

void VersusGame::drawTouchHint(s32 x, s32 y)
{
    drawPictureOnLower(pictures[frame < HINT_FRAMES / 2 ? TOUCH : TOUCH_PRESSED], x, y, OWN_PALETTE, OWN_PRIORITY);
}

void VersusGame::drawTime(s32 seconds)
{
    drawNumber(128, 12, seconds, ON_UPPER, 0, CENTERED, YELLOW_DIGITS);
    drawSpriteOnUpper(pictures[TIME], 96, 12, NULL);
}

void VersusGame::drawCoin(s32 x, s32 y, s32 side, s32 priority)
{
    drawSpriteOn(pictures[COIN], x, y, side, priority);
}

// ---------------------------------------------------------------- the frame

void VersusGame::startEndSequence(s32 step)
{
    if (current != NULL)
        current->endSequence.start(step);
}

s32 VersusGame::getPlayerInOrder(s32 index)
{
    return playerOrder[index];
}

bool VersusGame::isPaused()
{
    return false;
}

static inline void loadCommonSprites()
{
    void* tiles = FS::loadExtFile(FILE_VERSUS_SPRITE_TILES);
    MI_UncompressLZ16(tiles, (void*)(GX_VRAM_OBJ + 0x4000));
    MI_UncompressLZ16(tiles, (void*)(GXS_VRAM_OBJ + 0x4000));
    FS::unloadFile(tiles);
    void* palette = FS::loadExtFile(FILE_VERSUS_SPRITE_PALETTE);
    Game::flushDataCache(palette, 8 * PALETTE_SIZE);
    GX_LoadOBJPltt(palette, 8 * PALETTE_SIZE, 8 * PALETTE_SIZE);
    GXS_LoadOBJPltt(palette, 8 * PALETTE_SIZE, 8 * PALETTE_SIZE);
    FS::unloadFile(palette);
}

void VersusGame::setupDisplay()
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

bool VersusGame::preRender()
{
    if (!Scene::preRender())
        return false;
    drawBanners();
    if (!endSequence.stopped) {
        endSequence.draw();
        drawBanners();
    }
    drawSparks();
    return true;
}

void VersusGame::postUpdate(BaseReturnState state)
{
    Scene::postUpdate(state);
}

bool VersusGame::preUpdate()
{
    if (!Scene::preUpdate())
        return false;

    if (VersusEndSequence::jinglePlaying && Sound::countSecondMusic() == 0) {
        Sound::lowerMusicSlowly();
        VersusEndSequence::jinglePlaying = false;
    }
    if (!endSequence.stopped) {
        updateBanners();
        endSequence.update();
    }
    updateSparks();
    if (unk68 == 0 && !currentFader->isFadedIn())
        return false;
    if (++frame >= HINT_FRAMES)
        frame = 0;

    for (s32 i = 0; i < 4; i++) {
        if ((Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            && Math::stepFx<s32>(playerOrder[i], Net::connectedConsoleCount, 1))
            playerOrder[i] = 0;
    }
    return true;
}

// ---------------------------------------------------------------- beginning and end

void VersusGame::postDestroy(BaseReturnState state)
{
    if (state == STATE_SUCCESS)
        removeBanners(Banner::ALL_KINDS);
    GameScene::postDestroy(state);
}

void VersusGame::postCreate(BaseReturnState state)
{
    if (state == STATE_SUCCESS)
        startMusic();
    GameScene::postCreate(state);
}

bool VersusGame::preCreate()
{
    if (!Scene::preCreate())
        return false;
    setFader(&shapeFader);
    shapeFader.setShape(ShapeFader::STAR);
    visibleWindows = 0;
    visibleWindowsSub = 0;
    if (!Net::syncRandomFull())
        return false;
    firstPlayer = Net::getPacketTick(Net::localAid) % Net::connectedConsoleCount;
    if (get3DMode() != NO_3D)
        enable3D();
    else
        disable3D();
    VersusEndSequence::resetPositions();
    for (s32 i = 0; i < 4; i++)
        playerOrder[i] = i;
    setupDisplay();
    wifiIconOBJIndex = 0x258;
    wifiIconOBJPalette = 15;
    return true;
}

s32 VersusGame::get3DMode()
{
    return NO_3D;
}

void VersusGame::showResults()
{
    switchScene(SCENE_RESULTS, 0, 0);
}

void VersusGame::leave()
{
    switchScene(lobbyScene, 0, 0);
}

bool VersusGame::onVBlank()
{
    return true;
}

bool VersusGame::commitFrame()
{
    return true;
}

bool VersusGame::endFrame()
{
    return true;
}

bool VersusGame::beginFrame()
{
    return true;
}

VersusGame::~VersusGame()
{
    current = NULL;
}

VersusGame::VersusGame()
{
    unkB4 = 0;
    unkB8 = 0;
    current = this;
    score = 0;
    frame = 0;
}

}

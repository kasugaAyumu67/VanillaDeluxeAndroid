// ov127
#include "Minigame/GameScene.hpp"
#include "Math/Math.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/Mi.hpp"

namespace Minigame {

#define DRAWING_TILE_COUNT (GX_LCD_WIDTH / 8 * (GX_LCD_HEIGHT / 8))     // one for each place on the screen
#define TILE_SIZE 32                                                    // with 16 colors

const u16 drawingColors[16] = { 0, 0, GX_COLOR_WHITE };

GameScene* currentGame;
GameFrameHook gameFrameHook;
s32 screenGap;
u16 screen3D;
u32 drawnPixels;                        // the eight that a dot goes into

void GameScene::postDestroy(BaseReturnState state)
{
    if (state == STATE_SUCCESS) {
        frameHook = NULL;
        gameFrameHook.game = NULL;
    }
    Scene::postDestroy(state);
}

void GameScene::postCreate(BaseReturnState state)
{
    if (state == STATE_SUCCESS) {
        gameFrameHook.game = this;
        frameHook = &gameFrameHook;
    }
    Scene::postCreate(state);
}

void GameScene::onShuffle()
{
}

bool GameScene::isEndingDone(s32 step)
{
    return true;
}

void GameScene::restart(s32 step)
{
}

void GameScene::startOver(s32 step)
{
    restart(step);
}

// ---------------------------------------------------------------- music

s32 GameScene::getMusicUse()
{
    return currentGame != NULL ? currentGame->musicUse : NO_MUSIC;
}

s32 GameScene::getMusicID()
{
    return currentGame != NULL ? currentGame->musicID : Sound::BGM_VS_DICISION;
}

void GameScene::stopJingle()
{
    Sound::mixMusic(0, FULL_VOLUME, 0, FX32(FULL_VOLUME), true);
    if (currentGame != NULL && getMusicUse() == MUSIC_STARTS_OVER)
        Sound::playMusic(getMusicID());
}

void GameScene::playJingle(s32 musicID)
{
    if (currentGame == NULL)
        return;
    getMusicUse();
    s32 volume = isPuzzleObject(currentGame->id) ? 0 : 64;
    Sound::mixMusic(musicID, volume, FULL_VOLUME, FX32(FULL_VOLUME), true);
}

void GameScene::startMusicAgain()
{
    if (currentGame == NULL)
        return;
    switch (getMusicUse()) {
    case NO_MUSIC:
        Sound::stopMusic(1);
        break;
    case MUSIC_STARTS_OVER:
        Sound::playMusic(getMusicID());
        break;
    }
}

void GameScene::startMusic()
{
    if (currentGame == NULL)
        return;
    if (getMusicUse() == NO_MUSIC)
        Sound::stopMusic(1);
    else
        Sound::playMusic(getMusicID());
}

// ---------------------------------------------------------------- lines and dots

static inline u8* getTiles(s32 bg)
{
    switch (bg) {
    case 0:
        return (u8*)G2_GetBG0CharPtr();
    case 1:
        return (u8*)G2_GetBG1CharPtr();
    case 2:
        return (u8*)G2_GetBG2CharPtr();
    case 3:
        return (u8*)G2_GetBG3CharPtr();
    }
    return NULL;
}

static inline u8* getSubTiles(s32 bg)
{
    switch (bg) {
    case 0:
        return (u8*)G2S_GetBG0CharPtr();
    case 1:
        return (u8*)G2S_GetBG1CharPtr();
    case 2:
        return (u8*)G2S_GetBG2CharPtr();
    case 3:
        return (u8*)G2S_GetBG3CharPtr();
    }
    return NULL;
}

static inline u16* getMap(s32 bg)
{
    switch (bg) {
    case 0:
        return (u16*)G2_GetBG0ScrPtr();
    case 1:
        return (u16*)G2_GetBG1ScrPtr();
    case 2:
        return (u16*)G2_GetBG2ScrPtr();
    case 3:
        return (u16*)G2_GetBG3ScrPtr();
    }
    return NULL;
}

static inline u16* getSubMap(s32 bg)
{
    switch (bg) {
    case 0:
        return (u16*)G2S_GetBG0ScrPtr();
    case 1:
        return (u16*)G2S_GetBG1ScrPtr();
    case 2:
        return (u16*)G2S_GetBG2ScrPtr();
    case 3:
        return (u16*)G2S_GetBG3ScrPtr();
    }
    return NULL;
}

void GameScene::drawDot(s32 x, s32 y, s32 color, s32 size)
{
    s32 left = x - size / 2;
    s32 top = y - size / 2;
    for (s32 row = 0; row < size; row++) {
        for (s32 column = 0; column < size; column++) {
            s32 pixelX = left + column;
            s32 pixelY = top + row;
            if (pixelX < 0 || pixelX >= GX_LCD_WIDTH || pixelY < -GX_LCD_HEIGHT - screenGap)
                continue;

            bool upper = pixelY < -screenGap;
            if (upper ? !drawsOnBoth : pixelY < 0 || pixelY >= GX_LCD_HEIGHT)
                continue;
            if ((u32)drawingBG > 3)
                return;
            u8* tiles = upper ? getTiles(drawingBG) : getSubTiles(drawingBG);
            if (upper)
                pixelY += GX_LCD_HEIGHT + screenGap;

            // The video memory can't be written in bytes.
            u32* line = (u32*)(tiles + (pixelX / 8 + pixelY / 8 * (GX_LCD_WIDTH / 8)) * TILE_SIZE + (pixelY & 7) * sizeof(u32));
            MIi_CpuCopy32(line, &drawnPixels, sizeof(u32));
            s32 shift = (pixelX & 7) * 4;
            drawnPixels = (drawnPixels & ~(0xF << shift)) | color << shift;
            MIi_CpuCopy32(&drawnPixels, line, sizeof(u32));
        }
    }
}

void GameScene::drawLine(s32 x1, s32 y1, s32 x2, s32 y2, s32 color, s32 size)
{
    s32 x = x1;
    s32 y = y1;
    drawDot(x, y, color, size);
    if (x == x2 && y == y2)
        return;

    s32 distanceX = x2 - x;
    s32 distanceY = y2 - y;
    s32 width = MATH_ABS(distanceX);
    s32 height = MATH_ABS(distanceY);
    s32 stepX = distanceX >= 0 ? 1 : -1;
    s32 stepY = distanceY >= 0 ? 1 : -1;

    if (width >= height) {
        s32 error = width / 2;
        while (x != x2) {
            error += height;
            x += stepX;
            if (error > width) {
                y += stepY;
                error -= width;
            }
            drawDot(x, y, color, size);
        }
    } else {
        s32 error = height / 2;
        while (y != y2) {
            error += width;
            y += stepY;
            if (error > height) {
                x += stepX;
                error -= height;
            }
            drawDot(x, y, color, size);
        }
    }
}

void GameScene::setupDrawing(bool bothScreens, s32 bg, s32 palette)
{
    drawsOnBoth = bothScreens;
    drawingBG = bg;
    if ((u32)drawingBG > 3)
        return;

    for (s32 i = 0; i < DRAWING_TILE_COUNT; i++) {
        u16 entry = i + (palette << 12);
        if (drawsOnBoth)
            MIi_CpuClear16(entry, getMap(drawingBG) + i, sizeof(u16));
        MIi_CpuClear16(entry, getSubMap(drawingBG) + i, sizeof(u16));
    }

    if (drawsOnBoth)
        MI_CpuClear16(getTiles(drawingBG), DRAWING_TILE_COUNT * TILE_SIZE);
    MI_CpuClear16(getSubTiles(drawingBG), DRAWING_TILE_COUNT * TILE_SIZE);
    GX_LoadBGPltt(drawingColors, palette * sizeof(drawingColors), sizeof(drawingColors));
    GXS_LoadBGPltt(drawingColors, palette * sizeof(drawingColors), sizeof(drawingColors));
}

// ---------------------------------------------------------------- the current game

void GameScene::leaveGame()
{
    if (currentGame != NULL)
        currentGame->leave();
}

bool GameFrameHook::onVBlank()
{
    if (game != NULL)
        game->onVBlank();
    return true;
}

bool GameFrameHook::commitFrame()
{
    return game != NULL ? game->commitFrame() : true;
}

bool GameFrameHook::endFrame()
{
    if (game != NULL)
        game->endFrame();
    return true;
}

bool GameFrameHook::beginFrame()
{
    if (game != NULL)
        game->beginFrame();
    return true;
}

GameFrameHook::GameFrameHook()
{
    game = NULL;
}

s32 GameScene::getScore()
{
    return currentGame != NULL ? currentGame->score : 0;
}

s32 getScreenGap()
{
    return screenGap;
}

void setScreenGap(s32 pixels)
{
    screenGap = pixels;
}

GameScene::~GameScene()
{
    currentGame = NULL;
}

GameScene::GameScene()
{
    currentGame = this;
    frame = 0;
    const GameProfile* profile = getGameProfile(id);
    musicID = profile->musicID;
    musicUse = profile->musicUse;
}

void resetBackgroundOffsets()
{
    setBG0Offset(0, 0);
    setBG1Offset(0, 0);
    setBG2Offset(0, 0);
    setBG3Offset(0, 0);
    setSubBG0Offset(0, 0);
    setSubBG1Offset(0, 0);
    setSubBG2Offset(0, 0);
    setSubBG3Offset(0, 0);
}

void disableVRAMBanks()
{
    Scene::disableVRAMBanks();
}

}

// ov128
#include "Minigame/Games/HideAndBooSeek.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_BOO_WALL_TILES 0xD900
#define FILE_BOO_WALL_PALETTE 0xD901
#define FILE_BOO_DARK_WALL_SCREEN 0xD902
#define FILE_BOO_WALL_SCREEN 0xD903
#define FILE_BOO_ROOM_TILES 0xD904
#define FILE_BOO_ROOM_PALETTE 0xD905
#define FILE_BOO_ROOM_SCREEN 0xD906
#define FILE_BOO_SPRITE_TILES 0xD907
#define FILE_BOO_SPRITE_PALETTE 0xD908

#define DARK_TILES_SIZE 0x6000              // of the lower screen's background 0, a tile for each place
#define DARK_PIXELS 0x1111                  // color 1; 0 is rubbed away
#define BLACK_TILE 0x5300
#define NO_LEVEL 0xFF

static u32 hideAndBooSeekArchives[] = { FS::Archive::ARCHIVE_MG_TERESA, FS::Archive::ARCHIVE_END };

GameProfile hideAndBooSeekProfile = {
    HideAndBooSeek::create, SCENE_HIDE_AND_BOO_SEEK, SCENE_HIDE_AND_BOO_SEEK, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_MINICOIN, hideAndBooSeekArchives
};

// The stylus' trace, 4 bits for each pixel.
static u32 dotRows[8] = {
    0x00111100,
    0x01111110,
    0x11111111,
    0x11111111,
    0x11111111,
    0x11111111,
    0x01111110,
    0x00111100
};

const HideAndBooSeek::StateFunction HideAndBooSeek::phaseFunctions[] = {
    &HideAndBooSeek::updateStart, &HideAndBooSeek::updateLightOff, &HideAndBooSeek::updateSearch,
    &HideAndBooSeek::updateCount, &HideAndBooSeek::updateFinish
};

const HideAndBooSeek::IndexFunction HideAndBooSeek::largeBooFunctions[] = {
    &HideAndBooSeek::updateLargeBooStart, &HideAndBooSeek::updateLargeBooComeIn, &HideAndBooSeek::updateLargeBooLook,
    &HideAndBooSeek::updateLargeBooPull, &HideAndBooSeek::updateLargeBooGo
};

const HideAndBooSeek::IndexFunction HideAndBooSeek::booFunctions[] = {
    &HideAndBooSeek::updateBooStart, &HideAndBooSeek::updateBooInLight, &HideAndBooSeek::updateBooFadeOut,
    &HideAndBooSeek::updateBooHidden, &HideAndBooSeek::updateBooHiddenAndStill, &HideAndBooSeek::updateBooFound,
    &HideAndBooSeek::updateBooComeOut, &HideAndBooSeek::updateBooEscape
};

const HideAndBooSeek::IndexFunction HideAndBooSeek::luigiFunctions[] = {
    &HideAndBooSeek::updateLuigiComeUp, &HideAndBooSeek::updateLuigiStand, &HideAndBooSeek::updateLuigiWalkLeft,
    &HideAndBooSeek::updateLuigiWalkRight, &HideAndBooSeek::updateLuigiTurn, &HideAndBooSeek::updateLuigiLeave,
    &HideAndBooSeek::updateLuigiChangeClothes, &HideAndBooSeek::updateLuigiGone, &HideAndBooSeek::updateLuigiResult
};

HideAndBooSeek::~HideAndBooSeek()
{
}

void HideAndBooSeek::rub()
{
    if (!searching || timeUp)
        return;
    readTouch();
    bool tooShort = false;
    if (touching) {
        s32 x = touchX - lastTouchX;
        s32 y = touchY - lastTouchY;
        if (Math::sqrt64(x * x + y * y) <= 3)
            tooShort = true;
        if (!tooShort) {
            drawLine(lastTouchX, lastTouchY, touchX, touchY, 0, 8);
            rubSound = Sound::runSound(rubSound, Sound::SFX_ARCHIVE, Sound::SFX_MGS_SCRATCH, Sound::SET_PAN, 0, 0,
                                       Sound::getPan(FX32(touchX)), 0);
        }
    }
    if (!tooShort) {
        lastTouchX = touchX;
        lastTouchY = touchY;
    }
}

void HideAndBooSeek::readTouch()
{
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if (touch.down && !touching) {
        touchX = touch.x;
        touchY = touch.y;
        lastTouchX = touchX;
        lastTouchY = touchY;
        touching++;
    }
    if (!touch.down)
        touching = false;
    if (touching) {
        touchX = touch.x;
        touchY = touch.y;
    }
}

void HideAndBooSeek::clear()
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        boos[i].x = 0;
        boos[i].y = 0;
        boos[i].timer = 0;
        boos[i].frameTimer = 0;
        boos[i].turnTimer = 0;
        boos[i].active = false;
        boos[i].state = BOO_START;
        boos[i].unk19 = 0;
        boos[i].visible = false;
        boos[i].priority = 0;
        boos[i].found = false;
        boos[i].frame = 0;
        boos[i].facesRight = false;
        boos[i].fade = 0;
    }
    for (s32 i = 0; i < MAX_BOOS; i++) {
        marks[i].x = 0;
        marks[i].y = 0;
        marks[i].timer = 0;
        marks[i].active = false;
        marks[i].visible = false;
    }
    for (s32 i = 0; i < MAX_BOOS; i++) {
        smokes[i].active = false;
        smokes[i].visible = false;
    }
    touchX = 0;
    touchY = 0;
    lastTouchX = 0;
    lastTouchY = 0;
    unk2ABC = 0;
    unk2AC0 = 0;
    unk2AD0 = 0;
    waitTimer = 0;
    countTimer = 0;
    touching = false;
    won = false;
    searching = false;
    seconds = 0;
    secondFrames = 0;
    timeVisible = false;
    timeRuns = false;
    foundCount = 0;
    hideLargeBoo();
    hideRope();
    flickerTimer = 0;
    flickerStep = 0;
    hideLuigi();
    rubSound = 0;
    firstFound = NO_BOO;
    timeUp = false;
}

void HideAndBooSeek::updateFinish()
{
    updateLuigi();
    updateBoos();
    updateSmoke();
    if (waitTimer == 0)
        return;
    waitTimer--;
    if (waitTimer > 0)
        return;
    waitTimer = 0;
    if (won) {
        startEndSequence(EndSequence::CLEAR);
        addStar();
        setPoints(getStars());
    } else {
        if (isNewRecord())
            timeVisible = false;
        EndSequence::setGameOverPosition(128, -128);
        startEndSequence(EndSequence::GAME_OVER);
    }
    hidePauseHint();
}

void HideAndBooSeek::updateCount()
{
    updateLuigi();
    rub();
    if (waitTimer != 0) {
        waitTimer--;
        if (waitTimer > 0)
            return;
        if (won) {
            addNumbers();
            countTimer = 96;
        } else {
            addNumbers();
            showHiddenBoos();
            countTimer = 96;
        }
        return;
    }
    updateNumbers();
    updateBoos();
    if (areNumbersMoving())
        return;
    if (countTimer != 0) {
        updateFlicker();
        countTimer--;
        if (countTimer < 0)
            countTimer = 0;
        return;
    }
    clearNumbers();
    phase = FINISH;
    waitTimer = 96;
    GXS_SetVisibleWnd(0);
    visiblePlanesSub &= ~GX_PLANE_BG0;
    Sound::playGameSFX(Sound::SFX_MGS_THOJHO);
    showResultLuigi();
    if (won)
        Sound::playGameSFX(Sound::SFX_MGS_TDOWN);
}

void HideAndBooSeek::updateSearch()
{
    if (introTimer != 0) {
        introTimer--;
        if (introTimer == 0) {
            removeBanners(Banner::LEVEL);
            showPauseHint();
        }
    }
    updateTime();
    rub();
    updateBoos();
    checkAllHidden();
    startTime();
    updateLuigi();
    checkEnd();
}

void HideAndBooSeek::updateLightOff()
{
    updateLargeBoo();
    updateRope();
    updateBoos();
}

void HideAndBooSeek::updateStart()
{
    phase = LIGHT_OFF;
}

void HideAndBooSeek::drawDot(s32 x, s32 y, s32 color, s32 size)
{
    s32 left = x - size / 2;
    s32 top = y - size / 2;
    for (s32 row = 0; row < size; row++) {
        for (s32 column = 0; column < size; column++) {
            if ((dotRows[row] & 1 << column * 4) == 0)
                continue;
            s32 pixelX = left + column;
            s32 pixelY = top + row;
            if (pixelX < 0 || pixelX >= GX_LCD_WIDTH)
                continue;
            if (pixelY < -GX_LCD_HEIGHT - screenGap || pixelY < 0 || pixelY >= GX_LCD_HEIGHT)
                continue;

            // The video memory can't be written in bytes.
            u32 pixels;
            u32 line = (u32)G2S_GetBG0CharPtr() + ((pixelX / 8 + (pixelY / 8 << 5)) << 5) + ((pixelY & 7) << 2);
            MIi_CpuCopy32((const void*)line, &pixels, sizeof(u32));
            s32 shift = (pixelX & 7) * 4;
            pixels = (pixels & ~(0xF << shift)) | color << shift;
            MIi_CpuCopy32(&pixels, (void*)line, sizeof(u32));
        }
    }
}

void HideAndBooSeek::onHighScore()
{
    removeBanners(Banner::GAME_OVER);
}

void HideAndBooSeek::restart(s32 step)
{
    if (step == EndSequence::CLEAR) {
        setScore(score + 1);
    } else {
        stars = 0;
        setScore(0);
    }
    clear();
    startLargeBoo();
    showRope();
    setupLevel();
    MIi_CpuClear16(DARK_PIXELS, G2S_GetBG0CharPtr(), DARK_TILES_SIZE);
    phase = START;
    removeBanners(Banner::ALL_KINDS);
    introTimer = 32;
    showBanner(Banner::LEVEL, 128, 168, ON_UPPER, OWN_PRIORITY, Banner::USUAL_MOTION);
    void* tiles = FS::loadExtFile(FILE_BOO_SPRITE_TILES);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    FS::unloadFile(tiles);
}

s32 HideAndBooSeek::onRender()
{
    drawStars();
    drawNumbers();
    drawTheTime();
    drawMarks();
    drawSmoke();
    drawBoos();
    drawLargeBoo();
    drawRope();
    drawLuigi();
    return 1;
}

s32 HideAndBooSeek::onUpdate()
{
    (this->*phaseFunctions[phase])();
    updateMarks();
    return 1;
}

s32 HideAndBooSeek::onCreate()
{
    G2_SetBG2Priority(0);
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Control(GX_BGCNT(0, 0, 18, 4, 0));
    MIi_CpuClear16(BLACK_TILE, G2_GetBG2ScrPtr(), 0x800);
    visiblePlanes |= GX_PLANE_BG3;
    G2_SetBG3Priority(0);
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Control(GX_BGCNT(2, 0, 19, 4, 0));
    void* file = FS::loadExtFile(FILE_BOO_WALL_TILES);
    MI_UncompressLZ16(file, G2_GetBG2CharPtr());
    FS::unloadFile(file);
    file = FS::loadExtFile(FILE_BOO_WALL_PALETTE);
    GX_LoadBGPltt(file, 0x60, 0x1A0);
    FS::unloadFile(file);
    file = FS::loadExtFile(FILE_BOO_WALL_SCREEN);
    GX_LoadBG3Scr(file, 0, 0x800);
    FS::unloadFile(file);
    file = FS::loadExtFile(FILE_BOO_DARK_WALL_SCREEN);
    GX_LoadBG3Scr(file, 0x800, 0x800);
    FS::unloadFile(file);
    void* tiles = FS::loadExtFile(FILE_BOO_SPRITE_TILES);
    void* palette = FS::loadExtFile(FILE_BOO_SPRITE_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, 0x100);

    G2S_SetBG0Control(GX_BGCNT(0, 0, 2, 6, 0));
    G2S_BG0Mosaic(false);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG0Priority(0);
    MIi_CpuClear16(0, G2S_GetBG0ScrPtr(), 0x800);
    setupDrawing(false, 0, 0);
    MIi_CpuClear16(DARK_PIXELS, G2S_GetBG0CharPtr(), DARK_TILES_SIZE);
    visiblePlanesSub |= GX_PLANE_BG2;
    G2S_SetBG2Priority(1);
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Control(GX_BGCNT(0, 0, 4, 2, 0));
    file = FS::loadExtFile(FILE_BOO_ROOM_TILES);
    MI_UncompressLZ16(file, G2S_GetBG2CharPtr());
    FS::unloadFile(file);
    file = FS::loadExtFile(FILE_BOO_ROOM_PALETTE);
    GXS_LoadBGPltt(file, 0x60, 0x1A0);
    FS::unloadFile(file);
    file = FS::loadExtFile(FILE_BOO_ROOM_SCREEN);
    GXS_LoadBG2Scr(file, 0, 0x800);
    FS::unloadFile(file);
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, 0x100);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    setScreenGap(32);
    clear();
    level = NO_LEVEL;
    showRope();
    startLargeBoo();
    setupLevel();
    phase = LIGHT_OFF;
    introTimer = 32;
    showBanner(Banner::LEVEL, 128, 168, ON_UPPER, OWN_PRIORITY, Banner::USUAL_MOTION);
    EndSequence::setClearPosition(128, -128);
    stars = 0;
    return 1;
}

Object* HideAndBooSeek::create()
{
    return new HideAndBooSeek;
}

}

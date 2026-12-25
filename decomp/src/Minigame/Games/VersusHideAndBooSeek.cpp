// ov129
#include "Minigame/Games/VersusHideAndBooSeek.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/Sound.hpp"
#include "System/Touch.hpp"

namespace Minigame {

// The backgrounds are those of the game for one.
#define FILE_BOO_WALL_TILES 0xD900
#define FILE_BOO_WALL_PALETTE 0xD901
#define FILE_BOO_DARK_WALL_SCREEN 0xD902
#define FILE_BOO_WALL_SCREEN 0xD903
#define FILE_BOO_ROOM_TILES 0xD904
#define FILE_BOO_ROOM_PALETTE 0xD905
#define FILE_BOO_ROOM_SCREEN 0xD906
#define FILE_VERSUS_BOO_SPRITE_TILES 0xEC00
#define FILE_VERSUS_BOO_SPRITE_PALETTE 0xEC01

#define SCREEN_GAP 32
#define DARK_TILES_SIZE 0x6000              // of the lower screen's background 0, a tile for each place
#define DARK_PIXELS 0x1111                  // color 1; 0 is rubbed away
#define BLACK_TILE 0x5300
#define NO_LEVEL 0xFF

static const u32 versusHideAndBooSeekArchives[] = {
    FS::Archive::ARCHIVE_MG_TERESA, FS::Archive::ARCHIVE_VS_TERESA, FS::Archive::ARCHIVE_END
};

GameProfile versusHideAndBooSeekProfile = {
    VersusHideAndBooSeek::create, SCENE_VS_HIDE_AND_BOO_SEEK, SCENE_VS_HIDE_AND_BOO_SEEK, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_MINICOIN, versusHideAndBooSeekArchives
};

// The stylus' trace, 4 bits for each pixel.
static u32 versusDotRows[8] = {
    0x00111100,
    0x01111110,
    0x11111111,
    0x11111111,
    0x11111111,
    0x11111111,
    0x01111110,
    0x00111100
};

const VersusHideAndBooSeek::IndexFunction VersusHideAndBooSeek::lampFunctions[] = {
    &VersusHideAndBooSeek::updateLampStart, &VersusHideAndBooSeek::updateLampMove, &VersusHideAndBooSeek::updateLampOff
};

const VersusHideAndBooSeek::StateFunction VersusHideAndBooSeek::phaseFunctions[] = {
    &VersusHideAndBooSeek::updateStart, &VersusHideAndBooSeek::updateLightOff, &VersusHideAndBooSeek::updateSearch,
    &VersusHideAndBooSeek::updateCount, &VersusHideAndBooSeek::updateFinish
};

const VersusHideAndBooSeek::IndexFunction VersusHideAndBooSeek::largeBooFunctions[] = {
    &VersusHideAndBooSeek::updateLargeBooStart, &VersusHideAndBooSeek::updateLargeBooComeIn,
    &VersusHideAndBooSeek::updateLargeBooLook, &VersusHideAndBooSeek::updateLargeBooPull,
    &VersusHideAndBooSeek::updateLargeBooGo
};

const VersusHideAndBooSeek::IndexFunction VersusHideAndBooSeek::booFunctions[] = {
    &VersusHideAndBooSeek::updateBooStart, &VersusHideAndBooSeek::updateBooInLight,
    &VersusHideAndBooSeek::updateBooFadeOut, &VersusHideAndBooSeek::updateBooHidden,
    &VersusHideAndBooSeek::updateBooHiddenAndStill, &VersusHideAndBooSeek::updateBooFound,
    &VersusHideAndBooSeek::updateBooComeOut, &VersusHideAndBooSeek::updateBooEscape
};

void VersusHideAndBooSeek::rub()
{
    if (!searching || timeUp)
        return;
    bool tooShort = false;
    readTouch();
    if (touching) {
        s32 x = touchX - lastTouchX;
        s32 y = touchY - lastTouchY;
        if (x * x + y * y <= 3 * 3)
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

void VersusHideAndBooSeek::readTouch()
{
    const Touch::State& own = Touch::consoles[Net::localAid];
    if (own.down && !touching) {
        touchX = Touch::consoles[Touch::localConsoleID].x;
        touchY = Touch::consoles[Touch::localConsoleID].y;
        lastTouchX = touchX;
        lastTouchY = touchY;
        touching++;
    }
    if (!own.down)
        touching = false;
    if (touching) {
        touchX = Touch::consoles[Touch::localConsoleID].x;
        touchY = Touch::consoles[Touch::localConsoleID].y;
    }
}

void VersusHideAndBooSeek::clear()
{
    for (s32 i = 0; i < BOO_COUNT; i++) {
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
    for (s32 i = 0; i < BOO_COUNT; i++) {
        marks[i].x = 0;
        marks[i].y = 0;
        marks[i].timer = 0;
        marks[i].active = false;
        marks[i].visible = false;
    }
    for (s32 i = 0; i < SMOKE_COUNT; i++) {
        smokes[i].active = false;
        smokes[i].visible = false;
    }
    touchX = 0;
    touchY = 0;
    lastTouchX = 0;
    lastTouchY = 0;
    waitTimer = 0;
    countTimer = 0;
    touching = false;
    won = false;
    searching = false;
    foundCount = 0;
    hideLargeBoo();
    hideRope();
    flickerTimer = 0;
    flickerStep = 0;
    rubSound = 0;
    firstFound = NO_BOO;
    timeUp = false;
    endStarted = false;
    unk290.write(0);
    foundBoos.write(0);
    stopTime();
    cursors.reset();
    hideLamp();
    hideWallBoo();
}

void VersusHideAndBooSeek::updateFinish()
{
    updateLamp();
    updateBoos();
    updateSmoke();
    if (waitTimer != 0) {
        waitTimer--;
        if ((s16)waitTimer > 0)
            return;
        waitTimer = 0;
        if (seconds != 0) {
            setScore(score + 1);
            startEndSequence(VersusEndSequence::FADE_TO_NEXT_ROUND);
            return;
        }
        ranking.start();
        scoreboard.startFall(FX32(40));
        stopTime();
        countTimer = 0;
        return;
    }
    countTimer++;
    if (countTimer <= 32)
        return;
    if (countTimer >= 128)
        countTimer = 128;
    if (endStarted)
        return;
    s32 player = Net::localAid;
    if (scoreboard.isDraw())
        startEndSequence(VersusEndSequence::DRAW);
    else
        startEndSequence(VersusEndSequence::FIRST + VersusScoreboard::getPlayerPlace(player));
    endStarted++;
}

void VersusHideAndBooSeek::updateCount()
{
    updateLamp();
    rub();
    if (waitTimer != 0) {
        waitTimer--;
        if ((s16)waitTimer > 0)
            return;
        if (won) {
            addNames();
            countTimer = 96;
        } else {
            addNames();
            showHiddenBoos();
            countTimer = 96;
        }
        return;
    }
    updateNames();
    updateBoos();
    if (areNamesMoving())
        return;
    if (countTimer != 0) {
        updateFlicker();
        countTimer--;
        if ((s16)countTimer > 0)
            return;
        countTimer = 0;
        Net::setMarker(0);
        return;
    }
    if (!Net::checkMarker(0))
        return;
    Net::clearMarker(0);
    clearNames();
    phase = FINISH;
    waitTimer = 96;
    GXS_SetVisibleWnd(GX_WND_NONE);
    visiblePlanesSub &= ~GX_PLANE_BG0;
    Sound::playGameSFX(Sound::SFX_MGS_THOJHO);
    if (won)
        Sound::playGameSFX(Sound::SFX_MGS_TDOWN);
}

void VersusHideAndBooSeek::updateSearch()
{
    updateTime();
    rub();
    updateBoos();
    checkAllHidden();
    updateWallBoo();
    updateLamp();
    checkEnd();
}

void VersusHideAndBooSeek::updateLightOff()
{
    updateLargeBoo();
    updateRope();
    updateBoos();
}

void VersusHideAndBooSeek::updateStart()
{
    phase = LIGHT_OFF;
}

void VersusHideAndBooSeek::drawDot(s32 x, s32 y, s32 color, s32 size)
{
    s32 left = x - size / 2;
    s32 top = y - size / 2;
    for (s32 row = 0; row < size; row++) {
        for (s32 column = 0; column < size; column++) {
            if ((versusDotRows[row] & 1 << column * 4) == 0)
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

void VersusHideAndBooSeek::onHighScore()
{
    removeBanners(Banner::GAME_OVER);
}

void VersusHideAndBooSeek::restart(s32 step)
{
    clear();
    startLargeBoo();
    showRope();
    setupLevel();
    MIi_CpuClear16(DARK_PIXELS, G2S_GetBG0CharPtr(), DARK_TILES_SIZE);
    phase = START;
    removeBanners(Banner::ALL_KINDS);
}

s32 VersusHideAndBooSeek::onRender()
{
    drawLamp();
    drawNames();
    drawTheTime();
    scoreboard.draw();
    cursors.draw();
    drawWallBoo();
    drawMarks();
    drawSmoke();
    drawBoos();
    drawLargeBoo();
    drawRope();
    return true;
}

s32 VersusHideAndBooSeek::onUpdate()
{
    (this->*phaseFunctions[phase])();
    scoreboard.update();
    cursors.update();
    ranking.update();
    updateMarks();
    return true;
}

s32 VersusHideAndBooSeek::onCreate()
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
    loadGraphics(FILE_BOO_WALL_TILES, G2_GetBG2CharPtr);
    loadPalette(FILE_BOO_WALL_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    void* file = FS::loadExtFile(FILE_BOO_WALL_SCREEN);
    GX_LoadBG3Scr(file, 0, 0x800);
    FS::unloadFile(file);
    file = FS::loadExtFile(FILE_BOO_DARK_WALL_SCREEN);
    GX_LoadBG3Scr(file, 0x800, 0x800);
    FS::unloadFile(file);
    void* tiles = FS::loadExtFile(FILE_VERSUS_BOO_SPRITE_TILES);
    void* palette = FS::loadExtFile(FILE_VERSUS_BOO_SPRITE_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);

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
    loadGraphics(FILE_BOO_ROOM_TILES, G2S_GetBG2CharPtr);
    loadPalette(FILE_BOO_ROOM_PALETTE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    file = FS::loadExtFile(FILE_BOO_ROOM_SCREEN);
    GXS_LoadBG2Scr(file, 0, 0x800);
    FS::unloadFile(file);
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    setScreenGap(SCREEN_GAP);
    scoreboard.setup();
    scoreboard.moveToBottom();
    cursors.init();
    cursors.followTouch(ALL_PLAYERS);
    ranking.init();
    clear();
    setScore(0);
    level = NO_LEVEL;
    showRope();
    startLargeBoo();
    setupLevel();
    setupTime();
    phase = LIGHT_OFF;
    return true;
}

Object* VersusHideAndBooSeek::create()
{
    return new VersusHideAndBooSeek();
}

}

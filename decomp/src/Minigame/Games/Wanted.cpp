// ov128
#include "Minigame/Games/Wanted.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Nitro/Os.hpp"

namespace Minigame {

#define FILE_POSTER_TILES 0xD700                // of mg_luigi.narc: the upper screen, with the posters below its edge
#define FILE_POSTER_PALETTE 0xD701
#define FILE_POSTER_MAP 0xD702
#define FILE_BLACK_MAP 0xD703                   // loaded for nothing
#define FILE_LIGHT_TILES 0xD704                 // the lower screen after a level
#define FILE_LIGHT_PALETTE 0xD705
#define FILE_LIGHT_MAP 0xD706
#define FILE_WANTED_SPRITE_TILES 0xD707
#define FILE_WANTED_SPRITE_PALETTE 0xD708

#define TILE_BLACK 0x3E1
#define DARK_PALETTE 2
#define DARK_PALETTE_SUB 15
#define MAP_SIZE 0x800
#define DARK_TILES_START 0x4000

#define FIRST_TIME 10                           // seconds
#define MAX_TIME 50
#define BONUS_TIME 5
#define PENALTY_TIME 10

#define CENTER_X 128
#define CENTER_Y 96

const Wanted::ItemFunction Wanted::crossingFunctions[CROSSING_STEP_COUNT] = {
    &Wanted::crossOut, &Wanted::crossBack, &Wanted::settleSpotlight
};
const Wanted::ItemFunction Wanted::spotlightFunctions[SPOTLIGHT_STATE_COUNT] = {
    &Wanted::waitSpotlight, &Wanted::crossSpotlight, &Wanted::meetSpotlight
};
const Wanted::ItemFunction Wanted::windowFunctions[WINDOW_STEP_COUNT] = {
    &Wanted::openWindow, &Wanted::growWindow, &Wanted::closeWindow
};
const Wanted::Function Wanted::stateFunctions[STATE_COUNT] = {
    &Wanted::updateStart, &Wanted::updateIntro, &Wanted::updatePlay, &Wanted::updateEnd
};

Wanted::~Wanted()
{
}

void Wanted::postDestroy(BaseReturnState state)
{
    if (state == STATE_SUCCESS && OS_GetIrqFunction(OS_IE_H_BLANK) == onLineInterrupt) {
        u16 enabled;
        do {
            enabled = REG_IME;
            OS_DisableIrq();
        } while (enabled != 0);
        OS_DisableIrqMask(OS_IE_H_BLANK);
        GX_HBlankIntr(false);
        OS_SetIrqFunction(OS_IE_H_BLANK, NULL);
        OS_EnableIrq();
    }
    OnePlayerGame::postDestroy(state);
    Net::unused828 = false;
}

// ---------------------------------------------------------------- the round window: ShapeFader does the same

static inline void setLineWindows(const LineWindows* line)
{
    MIi_CpuCopy32(line, (void*)&REG_WIN0H, sizeof(LineWindows));
}

void Wanted::onLineInterrupt()
{
    OS_SetIrqCheckFlag(OS_IE_H_BLANK);
    s32 line = REG_VCOUNT + 1;
    if (line >= GX_LCD_HEIGHT)
        swapLineWindows();
    else if (REG_DISPSTAT & 2)                  // it is the horizontal blank
        setLineWindows(&lineWindows[shownLineWindows][line]);
}

void Wanted::swapLineWindows()
{
    shownLineWindows = readyLineWindows;
    setLineWindows(&lineWindows[shownLineWindows][0]);
}

void Wanted::cutWindow(s32 index)
{
    s32 next = shownLineWindows == 0;
    s32 radius = windows[index].radius >> 12;
    LineWindows* lines = lineWindows[next];
    for (s32 line = 0; line < CENTER_Y; line++) {
        if (line >= CENTER_Y - radius) {
            s32 height = line - CENTER_Y + radius;
            s32 halfWidth = Math::sqrt64(height * (radius * 2 - height));
            s32 left = (windows[0].x >> 12) - halfWidth;
            s32 right = halfWidth + (windows[0].x >> 12);
            if (left < 0)
                left = 0;
            if (right >= 255)
                right = 255;
            lines[line].left0 = left;
            lines[line].right0 = right;
        } else {
            lines[line].right0 = 0;
            lines[line].left0 = 0;
        }
    }
    // The lower half is the upper one's mirror image.
    for (s32 i = 0; i < CENTER_Y; i++) {
        lines[CENTER_Y + i].left0 = lines[CENTER_Y - 1 - i].left0;
        lines[CENTER_Y + i].right0 = lines[CENTER_Y - 1 - i].right0;
    }
    Game::flushDataCache(lineWindows, sizeof(lineWindows));
    readyLineWindows = next;
}

void Wanted::closeWindow(s32 index)
{
    windows[index].active = false;
    BOOL enabled = REG_IME;
    OS_DisableIrq();
    OS_DisableIrqMask(OS_IE_H_BLANK);
    GX_HBlankIntr(false);
    OS_SetIrqFunction(OS_IE_H_BLANK, NULL);
    if (enabled)
        OS_EnableIrq();
    GX_SetVisibleWnd(GX_WND_NONE);
    GXS_SetVisibleWnd(GX_WND_NONE);
    visiblePlanesSub |= GX_PLANE_BG2;
    Net::unused828 = false;
}

void Wanted::growWindow(s32 index)
{
    windows[index].radius += FX32(2);
    cutWindow(index);
    if (windows[index].radius >> 12 >= 160) {
        windows[index].step++;
        visiblePlanes &= ~GX_PLANE_BG2;
    }
}

void Wanted::openWindow(s32 index)
{
    if (!canFade())
        return;
    shownLineWindows = 0;
    cutWindow(index);
    shownLineWindows = 1;
    cutWindow(index);
    shownLineWindows = 0;

    BOOL enabled = REG_IME;
    OS_DisableIrq();
    OS_SetIrqFunction(OS_IE_H_BLANK, onLineInterrupt);
    GX_SetVisibleWnd(GX_WND_W0);
    visibleWindows = GX_WND_W0;
    G2_SetWnd0InsidePlane(GX_PLANE_BG3 | GX_PLANE_OBJ, true);
    G2_SetWndOutsidePlane(GX_PLANE_BG2 | GX_PLANE_OBJ, false);
    G2_SetWnd0Position(0, 0, 0, GX_LCD_HEIGHT);
    OS_EnableIrqMask(OS_IE_H_BLANK);
    GX_HBlankIntr(true);
    if (enabled)
        OS_EnableIrq();
    windows[index].step++;
    windowOpen++;
}

void Wanted::updateWindow()
{
    if (windows[0].active)
        (this->*windowFunctions[windows[0].step])(0);
}

void Wanted::startWindow()
{
    windows[0].active = true;
    windows[0].x = FX32(CENTER_X);
    windows[0].y = FX32(CENTER_Y);
    windows[0].step = OPEN_WINDOW;
    windows[0].radius = FX32(64);
    windows[0].speed = FX32(1);
    Net::unused828 = true;
}

// ---------------------------------------------------------------- "+5"

void Wanted::drawBonus()
{
    if (!bonus.visible)
        return;
    s32 x = bonus.x >> 12;
    s32 y = bonus.y >> 12;
    if (x <= 8)
        x = 8;
    if (x >= 240)
        x = 240;
    if (y <= 8)
        y = 8;
    if (y >= 184)
        y = 184;
    drawSpriteOnLower(pictures[RED_PLUS], x - 8, y, NULL);
    drawSpriteOnLower(digitPictures[RED_DIGITS + BONUS_TIME], x + 8, y, NULL);
}

void Wanted::updateBonus()
{
    if (!bonus.active)
        return;
    switch (bonus.step) {
    case 0:
        bonus.y += bonus.speed;
        bonus.speed -= FX32(0.0625);
        if (bonus.timer != 0) {
            bonus.timer--;
            return;
        }
        bonus.timer = 64;
        bonus.step++;
        break;
    case 1:
        if (bonus.timer != 0) {
            bonus.timer--;
            return;
        }
        bonus.visible = false;
        bonus.step++;
        addStar();
        setPoints(getStars());
        break;
    default:
        if (bonus.secondsLeft == 0) {
            bonus.active = false;
            return;
        }
        bonus.timer++;
        if (bonus.timer < 4)
            return;
        Sound::playGameSFX(Sound::SFX_MGS_TOUCH2);
        bonus.timer = 0;
        bonus.secondsLeft--;
        time++;
        if (time >= MAX_TIME) {
            time = MAX_TIME;
            secondTimer = 0;
        }
        break;
    }
}

void Wanted::startBonus(s32 face)
{
    bonus.active = true;
    bonus.x = faceX[face];
    bonus.y = faceY[face];
    bonus.timer = 16;
    bonus.step = 0;
    bonus.visible = true;
    bonus.secondsLeft = BONUS_TIME;
    bonus.speed = -FX32(0.9375);
}

// ---------------------------------------------------------------- the spotlights

void Wanted::drawSpotlights()
{
    for (s32 i = 0; i < SPOTLIGHT_COUNT; i++) {
        if (!spotlights[i].visible)
            continue;
        s32 x = spotlights[i].x >> 12;
        s32 y = spotlights[i].y >> 12;
        const GXOamAttr* part = spotlightPicture;
        bool last;
        do {
            GXOamAttr* sprite = drawSpriteOnUpper(part, x, y, OWN_PALETTE, 1, FX32(1), 0);
            if (sprite != NULL)
                sprite->mode = GX_OAM_MODE_OBJWND;
            last = part->attr3 == PICTURE_END;
            if (!last)
                part++;
        } while (!last);
    }
}

static inline void centerSpotlight(Wanted::Spotlight& light)
{
    light.x = FX32(CENTER_X);
    light.active = false;
    light.step = Wanted::CROSS;
}

static inline void runSpotlightSound(Wanted::Spotlight& light)
{
    light.soundID = Sound::runSound(light.soundID, Sound::SFX_ARCHIVE, Sound::SFX_MGS_SNRR1, 0);
}

void Wanted::meetSpotlight(s32 index)
{
    Spotlight& light = spotlights[index];
    light.frames++;
    if (light.frames == 26)
        Sound::playGameSFX(Sound::SFX_MGS_SNR1);
    light.x += light.speed;
    s32 x = light.x >> 12;
    if (index == 0) {
        light.speed -= FX32(0.078125);
        if (x >= CENTER_X && light.speed > 0) {
            centerSpotlight(light);
            removeBanners(Banner::LEVEL);
        }
    } else {
        light.speed += FX32(0.078125);
        if (x <= CENTER_X && light.speed < 0)
            centerSpotlight(light);
    }
}

void Wanted::settleSpotlight(s32 index)
{
    Spotlight& light = spotlights[index];
    light.x += light.speed;
    s32 x = light.x >> 12;
    bool there;
    if (index == 0) {
        light.speed += FX32(0.078125);
        there = x >= CENTER_X && light.speed > 0;
    } else {
        light.speed -= FX32(0.078125);
        there = x <= CENTER_X && light.speed < 0;
    }
    if (there) {
        centerSpotlight(light);
        if (index == 0)
            Sound::playGameSFX(Sound::SFX_MGS_SNR1);
        return;
    }
    if (index == 0)
        runSpotlightSound(light);
}

void Wanted::crossBack(s32 index)
{
    Spotlight& light = spotlights[index];
    light.frames++;
    if (light.frames == 53)
        Sound::playGameSFX(Sound::SFX_MGS_SNR1);
    if (index == 0 && light.frames <= 53)
        runSpotlightSound(light);
    if (!countDown(light.timer))
        return;
    light.x += light.speed;
    s32 x = light.x >> 12;
    if (index == 0) {
        light.speed += FX32(0.078125);
        if (x > CENTER_X)
            return;
    } else {
        light.speed -= FX32(0.078125);
        if (x < CENTER_X)
            return;
    }
    centerSpotlight(light);
    removeBanners(Banner::ALL_KINDS);
    showPauseHint();
}

void Wanted::crossOut(s32 index)
{
    Spotlight& light = spotlights[index];
    light.x += light.speed;
    s32 x = light.x >> 12;
    if (index == 0) {
        light.speed -= FX32(0.0625);
        if (x >= 320) {
            light.x = FX32(320);
            light.step++;
            light.timer = 16;
            light.speed = -FX32(6);
        }
    } else {
        light.speed += FX32(0.0625);
        if (x <= -64) {
            light.x = -FX32(64);
            light.step++;
            light.timer = 16;
            light.speed = FX32(6);
        }
    }
    if (index == 0)
        runSpotlightSound(light);
}

void Wanted::crossSpotlight(s32 index)
{
    (this->*crossingFunctions[spotlights[index].step])(index);
}

void Wanted::waitSpotlight(s32 index)
{
    static const s32 startX[SPOTLIGHT_COUNT] = { -64, 320 };

    Spotlight& light = spotlights[index];
    if (!countDown(light.timer))
        return;
    G2_SetWndOBJInsidePlane(GX_PLANE_BG3 | GX_PLANE_OBJ, true);
    G2_SetWndOutsidePlane(GX_PLANE_BG2 | GX_PLANE_OBJ, false);
    GX_SetVisibleWnd(GX_WND_OBJ);
    visibleWindows = GX_WND_OBJ;
    light.x = startX[index] << 12;
    light.y = FX32(CENTER_Y);
    light.visible = true;
    light.state = CROSSING;
    light.speed = index == 0 ? FX32(8) : -FX32(8);
    if (getRound() != 0) {
        light.state = MEETING;
        light.speed = index == 0 ? FX32(7) : -FX32(7);
    }
    light.soundID = 0;
}

bool Wanted::updateSpotlights()
{
    s32 activeCount = 0;
    for (s32 i = 0; i < SPOTLIGHT_COUNT; i++) {
        if (spotlights[i].active) {
            (this->*spotlightFunctions[spotlights[i].state])(i);
            activeCount++;
        }
    }
    return activeCount == 0;
}

void Wanted::startSpotlights()
{
    for (s32 i = 0; i < SPOTLIGHT_COUNT; i++) {
        spotlights[i].active = true;
        spotlights[i].state = WAITING;
        spotlights[i].timer = 0;
        spotlights[i].frames = 0;
        spotlights[i].visible = false;
        spotlights[i].step = CROSS;
    }
}

// ---------------------------------------------------------------- the time

void Wanted::drawTime()
{
    if (state < PLAY)
        return;
    drawSpriteOnUpper(pictures[TIME], CENTER_X, 16, NULL);
    drawLargeNumber(CENTER_X, 40, time, ON_UPPER, OWN_PRIORITY, FX32(0.5), 0);
}

void Wanted::countTime()
{
    if (time == 0) {
        Sound::playGameSFX(Sound::SFX_MGT_LUIGI_TIMEUP_M + wantedKind * VOICES_PER_KIND);
        Sound::playSFX(Sound::SFX_SYS_BUZZER);
        end(false);
        return;
    }
    secondTimer++;
    if (secondTimer < 60)
        return;
    secondTimer = 0;
    countDown(time);
    Sound::playGameSFX(time <= 2 ? Sound::SFX_MGT_COUNT_TIMER_0 : Sound::SFX_MGT_COUNT_TIMER_1);
}

// ---------------------------------------------------------------- "-10"

void Wanted::drawPenalties()
{
    for (s32 i = 0; i < MAX_PENALTIES; i++) {
        if (!penalties[i].visible)
            continue;
        s32 x = penalties[i].x >> 12;
        s32 y = penalties[i].y >> 12;
        if (x <= 16)
            x = 16;
        if (x >= 224)
            x = 224;
        if (y <= 8)
            y = 8;
        if (y >= 184)
            y = 184;
        drawSpriteOnLower(pictures[BLUE_MINUS], x - 16, y, NULL);
        drawSpriteOnLower(digitPictures[BLUE_DIGITS + PENALTY_TIME / 10], x, y, NULL);
        drawSpriteOnLower(digitPictures[BLUE_DIGITS + PENALTY_TIME % 10], x + 16, y, NULL);
    }
}

void Wanted::updatePenalties()
{
    for (s32 i = 0; i < MAX_PENALTIES; i++) {
        Penalty& penalty = penalties[i];
        if (!penalty.active)
            continue;
        if (penalty.step == 0) {
            if (countDown(penalty.timer)) {
                penalty.timer = 64;
                penalty.step++;
            } else {
                penalty.y += penalty.speed;
                penalty.speed += FX32(0.0625);
            }
        } else if (countDown(penalty.timer)) {
            penalty.timer = 0;
            penalty.active = false;
            penalty.visible = false;
        }
    }
}

void Wanted::addPenalty(s32 face)
{
    for (s32 i = 0; i < MAX_PENALTIES; i++) {
        if (penalties[i].active)
            continue;
        penalties[i].active = true;
        penalties[i].visible = true;
        penalties[i].timer = 16;
        penalties[i].x = faceX[face];
        penalties[i].y = faceY[face];
        penalties[i].speed = FX32(1.0625);
        penalties[i].step = 0;
        time -= PENALTY_TIME;
        if ((s16)time < 0)
            time = 0;
        return;
    }
}

// ---------------------------------------------------------------- the game

void Wanted::reset()
{
    for (s32 i = 0; i < MAX_FACES; i++) {
        faceX[i] = 0;
        faceY[i] = 0;
        faceSpeedX[i] = 0;
        faceSpeedY[i] = 0;
        faceMotions[i] = PLACED;
        faceActive[i] = false;
        faceKinds[i] = MARIO;
        faceTimers[i] = 0;
        faceAngles[i] = 0;
        faceVisible[i] = false;
    }
    for (s32 i = 0; i < MAX_PENALTIES; i++) {
        penalties[i].x = 0;
        penalties[i].y = 0;
        penalties[i].timer = 0;
        penalties[i].active = false;
        penalties[i].visible = false;
    }
    for (s32 i = 0; i < SPOTLIGHT_COUNT; i++) {
        spotlights[i].active = false;
        spotlights[i].visible = false;
    }
    bonus.active = false;
    bonus.visible = false;
    windows[0].active = false;
    windows[0].x = 0;
    windows[0].y = 0;
    windows[0].step = OPEN_WINDOW;
    windows[0].radius = 0;
    for (s32 x = 0; x < GRID_WIDTH; x++) {
        for (s32 y = 0; y < GRID_HEIGHT; y++)
            grid[x][y] = false;
    }
    foundVisible = false;
    foundX = CENTER_X;
    foundY = CENTER_Y;
    endTimer = 0;
    wantedNumber = 0;
    notStarted = true;
    found = false;
    placed = false;
    windowOpen = false;
}

void Wanted::updateEnd()
{
    updateWindow();
    if (!windowOpen)
        return;
    updatePenalties();
    updateBonus();

    s32 blinkingCount = 0;
    for (s32 i = 0; i < MAX_FACES; i++) {
        if (faceActive[i] && faceMotions[i] == BLINK) {
            blinkingCount++;
            (this->*motionFunctions[faceMotions[i]])(i);
        }
    }
    if (blinkingCount != 0)
        return;
    for (s32 i = 0; i < MAX_FACES; i++) {
        if (faceVisible[i] == true)
            faceVisible[i] = false;
    }

    if (endTimer == 0)
        return;
    foundVisible = true;
    endTimer--;
    if ((s16)endTimer > 0)
        return;
    endTimer = 0;
    foundVisible = false;
    if (!found)
        startEndSequence(EndSequence::GAME_OVER);
    else if (getRound() == 4)
        startEndSequence(EndSequence::NEXT_LEVEL);
    else
        restart(EndSequence::NONE);
    hidePauseHint();
}

void Wanted::updatePlay()
{
    countTime();
    if (state == END)
        return;
    updateFaces();
    touchFaces();
    updatePenalties();
}

void Wanted::updateIntro()
{
    for (s32 i = 0; i < 8; i++)
        placeFace();
    if (updateSpotlights() && placed) {
        state = PLAY;
        notStarted = false;
    }
}

void Wanted::updateStart()
{
    foundVisible = false;
    startSpotlights();
    state = INTRO;
    chooseWanted();
}

static inline void showLevel()
{
    showBanner(Banner::LEVEL, CENTER_X, 168, ON_UPPER, OWN_PRIORITY, Banner::USUAL_MOTION);
}

void Wanted::restart(s32 step)
{
    if (found) {
        foundCount++;
        setScore(score + 1);
    }
    if (step == EndSequence::GAME_OVER) {
        time = FIRST_TIME;
        setScore(0);
        setStars(0);
        setPoints(getStars());
    }
    removeBanners(Banner::ALL_KINDS);
    reset();
    choosePattern();
    state = START;
    visiblePlanes |= GX_PLANE_BG2;
    visiblePlanesSub &= ~GX_PLANE_BG2;
    showLevel();
}

s32 Wanted::onRender()
{
    drawStars();
    drawSpotlights();
    drawBonus();
    drawPenalties();
    drawFoundFace();
    drawTime();
    drawFaces();
    return 1;
}

s32 Wanted::onUpdate()
{
    (this->*stateFunctions[state])();
    return 1;
}

s32 Wanted::onCreate()
{
    void* posterTiles = FS::loadExtFile(FILE_POSTER_TILES);
    if (posterTiles == NULL)
        return 0;
    visiblePlanes |= GX_PLANE_BG3;
    G2_SetBG3Priority(2);
    G2_SetBG3Control(GX_BGCNT(0, 0, 18, 6, 0));
    MI_UncompressLZ16(posterTiles, G2_GetBG3CharPtr());
    loadPalette(FILE_POSTER_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadPalette(FILE_POSTER_MAP, GX_LoadBG3Scr, 0, MAP_SIZE);

    // What is dark: all but the windows.
    visiblePlanes |= GX_PLANE_BG2;
    G2_SetBG2Priority(0);
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Control(GX_BGCNT(0, 0, 20, 4, 0));
    loadGraphics(FILE_LIGHT_TILES, G2_GetBG2CharPtr, DARK_TILES_START);
    loadPalette(FILE_LIGHT_PALETTE, GX_LoadBGPltt, DARK_PALETTE * 0x20, 0x20);
    MIi_CpuClear16(DARK_PALETTE << 12 | TILE_BLACK, G2_GetBG2ScrPtr(), MAP_SIZE);

    void* tiles = FS::loadExtFile(FILE_WANTED_SPRITE_TILES);
    void* palette = FS::loadExtFile(FILE_WANTED_SPRITE_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);

    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Control(GX_BGCNT(0, 0, 18, 4, 0));
    loadGraphics(FILE_LIGHT_TILES, G2S_GetBG2CharPtr, DARK_TILES_START);
    loadPalette(FILE_LIGHT_PALETTE, GXS_LoadBGPltt, DARK_PALETTE_SUB * 0x20, 0x20);
    loadPalette(FILE_LIGHT_MAP, GXS_LoadBG2Scr, 0, MAP_SIZE);

    visiblePlanesSub |= GX_PLANE_BG3;
    G2S_SetBG3Priority(0);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 20, 4, 0));
    void* map = FS::loadExtFile(FILE_BLACK_MAP);
    MIi_CpuClear16(DARK_PALETTE_SUB << 12 | TILE_BLACK, G2S_GetBG3ScrPtr(), MAP_SIZE);
    FS::unloadFile(map);

    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    foundCount = 0;
    reset();
    pattern = 0xFF;
    choosePattern();
    state = START;
    FS::unloadFile(posterTiles);
    setScreenGap(48);
    time = FIRST_TIME;
    showLevel();
    EndSequence::setRecordPosition(CENTER_X, -28);
    stars = 0;
    return 1;
}

static const u32 wantedArchives[] = { FS::Archive::ARCHIVE_MG_LUIGI, FS::Archive::ARCHIVE_END };

GameProfile wantedProfile = {
    Wanted::create, SCENE_WANTED, SCENE_WANTED, GameScene::MUSIC_STARTS_OVER, Sound::BGM_CASINOM3, wantedArchives
};

Object* Wanted::create()
{
    return new Wanted;
}

}

// ov128
#include "Minigame/Games/TrampolineTime.hpp"
#include "Graphics/SpriteList.hpp"
#include "Math/Math.hpp"
#include "Minigame/Fader.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/MissMark.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_TRAMPOLINE_SCREEN 0xDA00
#define FILE_TRAMPOLINE_TILES 0xDA01
#define FILE_TRAMPOLINE_PALETTE 0xDA02
#define FILE_TRAMPOLINE_SPRITE_PALETTE 0xDA04
#define FILE_TRAMPOLINE_SPRITE_TILES 0xDA05

#define LINE_BG 3
#define LINE_TILES_SIZE 0x6000              // a tile for each place
#define LINE_PALETTE 7
#define LINE_COLOR 2
#define LINE_SIZE 4
#define FLOOR_LINE_SIZE 12

#define FLOOR_LINE_LEFT 24                  // pixels
#define FLOOR_LINE_RIGHT 232
#define FLOOR_LINE_Y 176
#define FLOOR_LINE_TIME 90

#define LOWEST_FLOORS 32                    // height
#define HIGHEST_FLOORS 80
#define SHAKE_TIME 120
#define MARIOS_PER_LEVEL 10                 // they get faster, and the floors higher
#define MARIO_INTERVAL 360
#define MOST_MARIOS_AT_FIRST 3              // in play

#define DOOR_WIDTH 32
#define DOOR_TIME 720                       // up to twice as long
#define DOOR_BLINK_TIME 60
#define DOOR_BLINK_STEP 10
#define EDGE 36                             // lines there aren't trampolines
#define HALF_FIELD_OF_VIEW 0x400

enum { LAMP_ON, LAMP_OFF, LAMP_PICTURES };

BOOL TrampolineTime::fading = true;

static u32 trampolineTimeArchives[] = {
    FS::Archive::ARCHIVE_MG_MARIO_MODEL, FS::Archive::ARCHIVE_MG_TRAMPOLINE, FS::Archive::ARCHIVE_END
};

GameProfile trampolineTimeProfile = {
    TrampolineTime::create, SCENE_TRAMPOLINE_TIME, SCENE_TRAMPOLINE_TIME, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_MINIVOCAL, trampolineTimeArchives
};

static GXOamAttr lampOff[] = {
    LAST_SPRITE(-8, -4, SPRITE_16X8, 122, 1)
};

static GXOamAttr lampOn[] = {
    LAST_SPRITE(-8, -4, SPRITE_16X8, 120, 1)
};

static GXOamAttr* lampPictures[LAMP_PICTURES] = { lampOn, lampOff };

static GXOamAttr door[] = {
    SPRITE(-16, 8, SPRITE_32X16, 24, 1),
    LAST_SPRITE(-16, -24, SPRITE_32X32, 20, 1)
};

static GXOamAttr* doorPicture = door;

static GXOamAttr arrow[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32, 28, 1)
};

static GXOamAttr* arrowPicture = arrow;

static const s32 doorYs[TrampolineMarios::FLOOR_COUNT] = { -48, 120 };      // with the floors at 0, in the lower screen's pixels

static const u16 lineColors[16] = { 0, 0, 0x7FFF };

DoorScore* DoorScores::newest;
s32 DoorScores::count;
DoorScore* DoorScores::scores;
static u32 linePixels;
BOOL TrampolineTime::doorsHeld;

TrampolineTime::~TrampolineTime()
{
}

DoorScore::~DoorScore()
{
}

// ---------------------------------------------------------------- the arrow and the numbers at the doors

void DoorArrow::draw(s32 height)
{
    if (active && visible)
        drawPictureOnBoth(arrowPicture, 208, doorYs[door] - height - 8, OWN_PALETTE, OWN_PRIORITY);
}

void DoorArrow::update()
{
    if (!active)
        return;
    if (Math::step<s16>(timer, 0, 1))
        active = false;
    if (timer / 10 & 1)
        visible = false;
    else
        visible = true;
}

void DoorArrow::show(s32 door)
{
    this->door = door;
    timer = 60;
    visible = true;
    active = true;
    Sound::playGameSFX(Sound::SFX_MGS_GOLSIG);
}

void DoorArrow::hide()
{
    active = false;
    visible = false;
}

DoorArrow::DoorArrow()
{
    active = false;
    visible = false;
}

void DoorScore::draw()
{
    if (active)
        OnePlayerGame::drawNumber(position.x >> 12, position.y >> 12, number, ON_BOTH, OWN_PRIORITY,
                                  OnePlayerGame::CENTERED, OnePlayerGame::YELLOW_DIGITS);
}

void DoorScore::update()
{
    if (!active)
        return;
    if (Math::step<s16>(timer, 0, 1)) {
        unlink();
        active = false;
    }
    position.x += velocity.x;
    Math::stepFx<fx32>(position.y, goal.y, FX32(1.5));
    velocity *= FX32(0.9375);
}

void DoorScore::start(fx32 y, s32 number)
{
    position.x = FX32(272);
    position.y = y;
    velocity.x = -FX32(4);
    velocity.y = 0;
    goal.x = FX32(192);
    goal.y = y;
    timer = 128;
    active = true;
    this->number = number;
    link();
}

void DoorScore::unlink()
{
    DoorScore* newer = DoorScores::newest;
    if (newer == this) {
        DoorScores::newest = next;
        return;
    }
    for (DoorScore* score = newer->next; score != NULL; score = score->next) {
        if (score == this) {
            newer->next = next;
            return;
        }
        newer = score;
    }
}

void DoorScore::link()
{
    next = DoorScores::newest;
    DoorScores::newest = this;
    fx32 y = position.y - FX32(16);
    for (DoorScore* score = next; score != NULL; score = score->next) {
        score->goal.y = y;
        y -= FX32(16);
    }
}

void DoorScores::draw()
{
    for (DoorScore* score = newest; score != NULL; score = score->next)
        score->draw();
}

void DoorScores::update()
{
    for (s32 i = 0; i < count; i++)
        scores[i].update();
}

void DoorScores::removeAll()
{
    for (s32 i = 0; i < count; i++)
        scores[i].active = false;
    newest = NULL;
}

void DoorScores::add(fx32 y, s32 number)
{
    for (s32 i = count - 1; i >= 0; i--) {
        if (!scores[i].active) {
            scores[i].start(y, number);
            return;
        }
    }
}

void DoorScores::setup(DoorScore* scores, s32 count)
{
    DoorScores::scores = scores;
    DoorScores::count = count;
}

// ---------------------------------------------------------------- drawing lines

void TrampolineTime::drawDot(s32 x, s32 y, s32 color, s32 size)
{
    s32 left = x - size / 2;
    s32 top = y - size / 2;
    for (s32 row = 0; row < size; row++) {
        for (s32 column = 0; column < size; column++) {
            s32 pixelX = left + column;
            s32 pixelY = top + row;
            if (pixelX < 0 || pixelX >= GX_LCD_WIDTH || pixelY < 0 || pixelY >= GX_LCD_HEIGHT)
                continue;

            u8* tiles;
            switch (drawingBG) {
            case 0:
                tiles = (u8*)G2_GetBG0CharPtr();
                break;
            case 1:
                tiles = (u8*)G2_GetBG1CharPtr();
                break;
            case 2:
                tiles = (u8*)G2_GetBG2CharPtr();
                break;
            case 3:
                tiles = (u8*)G2_GetBG3CharPtr();
                break;
            default:
                return;
            }

            // The video memory can't be written in bytes.
            u8* line = tiles + (pixelX / 8 + pixelY / 8 * (GX_LCD_WIDTH / 8)) * 32 + (pixelY & 7) * sizeof(u32);
            MIi_CpuCopy32(line, &linePixels, sizeof(u32));
            s32 shift = (pixelX & 7) * 4;
            linePixels = (linePixels & ~(0xF << shift)) | color << shift;
            MIi_CpuCopy32(&linePixels, line, sizeof(u32));
        }
    }
}

void TrampolineTime::setupLines(s32 bg)
{
    drawsOnBoth = true;
    drawingBG = bg;
    u16* screen;
    void* tiles;
    switch (drawingBG) {
    case 0:
        screen = (u16*)G2_GetBG0ScrPtr();
        tiles = G2_GetBG0CharPtr();
        break;
    case 1:
        screen = (u16*)G2_GetBG1ScrPtr();
        tiles = G2_GetBG1CharPtr();
        break;
    case 2:
        screen = (u16*)G2_GetBG2ScrPtr();
        tiles = G2_GetBG2CharPtr();
        break;
    case 3:
        screen = (u16*)G2_GetBG3ScrPtr();
        tiles = G2_GetBG3CharPtr();
        break;
    default:
        return;
    }
    u16 tile = LINE_PALETTE << 12;
    for (s32 i = 0; i < 0x300; i++)
        MIi_CpuClear16(tile++, screen++, sizeof(u16));
    MIi_CpuClear16(0, tiles, LINE_TILES_SIZE);
    GX_LoadBGPltt(lineColors, LINE_PALETTE * 0x20, sizeof(lineColors));
}

bool TrampolineTime::beginFrame()
{
    if (!OnePlayerGame::beginFrame())
        return false;
    if (Scene::currentFader->isFadedIn())
        fading = false;
    else if (Scene::currentFader->isFading())
        fading = true;
    if (fading)
        return false;
    if (isPaused())
        return false;
    if (lineDone) {
        if ((lineStart.x < EDGE && lineEnd.x < EDGE)
            || (lineStart.x > GX_LCD_WIDTH - EDGE - 8 && lineEnd.x > GX_LCD_WIDTH - EDGE - 8)) {
            Sound::playSFX(Sound::SFX_SYS_BUZZER);
        } else {
            Vec2s start = lineStart;
            Vec2s end = lineEnd;
            if (Trampoline::place(start, end))
                Sound::playSFXAt(Sound::SFX_MGS_TRPOL2, (lineStart.x + lineEnd.x) << 11);
            else
                Sound::playSFX(Sound::SFX_SYS_BUZZER);
        }
        MIi_CpuClear16(0, G2_GetBG3CharPtr(), LINE_TILES_SIZE);
        drawing = false;
        lineDone = false;
    }
    return true;
}

bool TrampolineTime::onVBlank()
{
    return OnePlayerGameDouble3D::onVBlank();
}

// The background is as high as both screens; the line is only on the lower one.
bool TrampolineTime::commitFrame()
{
    if (!OnePlayerGameDouble3D::commitFrame())
        return false;
    if (!isPaused()) {
        if (screen3D == 0) {
            visiblePlanes &= ~GX_PLANE_BG3;
            setBG2Offset(0, height + shake);
            G2_SetBG2Offset(0, height + shake);
        } else {
            visiblePlanes |= GX_PLANE_BG3;
            setBG2Offset(0, height + GX_LCD_HEIGHT + shake + getScreenGap());
            G2_SetBG2Offset(0, height + GX_LCD_HEIGHT + shake + getScreenGap());
        }
    }
    return true;
}

// ---------------------------------------------------------------- the scene

s32 TrampolineTime::onDestroy()
{
    saveResult();
    return 1;
}

s32 TrampolineTime::onRender()
{
    arrow.draw(height);
    DoorScores::draw();
    if (screen3D == 1) {
        s32 x = 110;
        s32 lives = TrampolineMarios::livesLeft;
        for (s32 i = 0; i < 3; i++) {
            if (i >= lives)
                drawSpriteOnUpper(pictures[TIMES], x, 12, NULL);
            else
                drawPictureOnUpper(trampolineMarioPicture, x, 12, OWN_PALETTE, OWN_PRIORITY);
            x += 18;
        }
    }
    drawPoints(TrampolineMarios::score, 4);

    s32 upperLamp = LAMP_OFF;
    s32 lowerLamp = LAMP_OFF;
    if (openDoor == TrampolineMarios::UPPER_FLOOR && lampOn)
        upperLamp = LAMP_ON;
    if (openDoor != TrampolineMarios::UPPER_FLOOR && lampOn)
        lowerLamp = LAMP_ON;
    s32 y = doorYs[TrampolineMarios::UPPER_FLOOR] - (height + shake);
    drawPictureOnBoth(doorPicture, doorOffsets[TrampolineMarios::UPPER_FLOOR] + 248, y, OWN_PALETTE, 2);
    drawPictureOnBoth(lampPictures[upperLamp], 240, y - 32, OWN_PALETTE, 2);
    y = doorYs[TrampolineMarios::LOWER_FLOOR] - (height + shake);
    drawPictureOnBoth(doorPicture, doorOffsets[TrampolineMarios::LOWER_FLOOR] + 248, y, OWN_PALETTE, 2);
    drawPictureOnBoth(lampPictures[lowerLamp], 240, y - 32, OWN_PALETTE, 2);

    if (!picture3DHidden) {
        TrampolineMarios::draw();
        Trampoline::drawAll();
    }
    return 1;
}

s32 TrampolineTime::onUpdate()
{
    s32 lastScore = TrampolineMarios::score;
    DoorScores::update();
    (this->*updateState)();
    updateLine();
    arrow.update();
    if (lastScore != TrampolineMarios::score)
        setPoints(TrampolineMarios::score);
    return 1;
}

void TrampolineTime::updateLine()
{
    if (!canDraw) {
        drawing = false;
        return;
    }
    const Touch::State* touch = &Touch::consoles[Touch::localConsoleID];
    if (touch->down && touch->changed) {
        lineEnd.x = touch->x;
        lineStart.x = lineEnd.x;
        lineEnd.y = touch->y;
        lineStart.y = lineEnd.y;
        drawing = true;
        drawingSound = 0;
    }
    if (drawing != true)
        return;
    touch = &Touch::consoles[Touch::localConsoleID];
    if (touch->down) {
        drawLine(lineEnd.x, lineEnd.y, touch->x, touch->y, LINE_COLOR, LINE_SIZE);
        touch = &Touch::consoles[Touch::localConsoleID];
        lineEnd.x = touch->x;
        lineEnd.y = touch->y;
        // The game mixes up the pitch and the pan here and in updateFloorLine().
        drawingSound = Sound::runSound(drawingSound, Sound::SFX_ARCHIVE, Sound::SFX_MGS_MAKETRP, Sound::SET_PITCH, 0,
                                       Sound::getPan(FX32(lineEnd.x)), 0, 0);
    } else if (touch->changed) {
        lineDone = true;
    }
}

// ---------------------------------------------------------------- the doors

void TrampolineTime::releaseDoors()
{
    doorsHeld = false;
}

void TrampolineTime::holdDoors()
{
    doorsHeld = true;
}

void TrampolineTime::setOpenDoor(s32 door)
{
    TrampolineMarios::openDoor = door;
    openDoor = door;
}

s32 TrampolineTime::getOpenDoor()
{
    return openDoor;
}

// ---------------------------------------------------------------- the states

void TrampolineTime::updateOver()
{
}

void TrampolineTime::updateGameOver()
{
    Math::stepFx<s32>(timer, 0, 1);
    if (timer >= 120)
        return;
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if (timer != 0 && !(touch.down && touch.changed))
        return;
    MIi_CpuClear16(0, G2_GetBG3CharPtr(), LINE_TILES_SIZE);
    picture3DHidden = true;
    updateState = &TrampolineTime::updateOver;
}

void TrampolineTime::updateLeaving()
{
    TrampolineMarios::update();
    if (!Math::stepFx<s32>(timer, 0, 1) || !TrampolineMarios::areAllHidden())
        return;
    startEndSequence(EndSequence::GAME_OVER);
    hidePauseHint();
    timer = 180;
    updateState = &TrampolineTime::updateGameOver;
}

void TrampolineTime::startLeaving()
{
    TrampolineMarios::leaveAll();
    timer = 90;
    updateState = &TrampolineTime::updateLeaving;
}

void TrampolineTime::updatePlaying()
{
    s32 lastScore = TrampolineMarios::score;
    Trampoline::updateAll();
    TrampolineMarios::update();
    if (TrampolineMarios::score > lastScore && TrampolineMarios::score == 3)
        hidePauseHint();
    updateHeight();

    if (TrampolineMarios::livesLeft == 0) {
        canDraw = false;
        startLeaving();
    } else if (Math::stepFx<s32>(timer, 0, 1)) {
        if (TrampolineMarios::score >= 5 || TrampolineMarios::inPlayCount < MOST_MARIOS_AT_FIRST) {
            for (s32 i = 0; i < TRAMPOLINE_MARIOS; i++) {
                if (marios[i].isHidden()) {
                    marios[i].enter();
                    break;
                }
            }
        }
        timer = MARIO_INTERVAL;
        s32 less = TrampolineMarios::score * 2;
        if (less > MARIO_INTERVAL / 2)
            less = MARIO_INTERVAL / 2;
        timer -= less;
    }

    if (!doorsHeld && Math::step<s16>(doorTimer, 0, 1)) {
        if (getOpenDoor() != TrampolineMarios::UPPER_FLOOR) {
            setOpenDoor(TrampolineMarios::UPPER_FLOOR);
            arrow.show(openDoor);
        } else {
            setOpenDoor(TrampolineMarios::LOWER_FLOOR);
            arrow.show(openDoor);
        }
        Sound::playGameSFX(Sound::SFX_MGS_GOLDOR);
        doorTimer = ((s32)(Net::getRandom12() * DOOR_TIME) >> 12) + DOOR_TIME;
        blinkTimer = 0;
        lampOn = true;
    }
    if (doorTimer <= DOOR_BLINK_TIME && Math::step<s16>(blinkTimer, 0, 1)) {
        blinkTimer = DOOR_BLINK_STEP;
        lampOn = !lampOn;
    }

    if (openDoor != TrampolineMarios::UPPER_FLOOR) {
        Math::stepFx<s32>(doorOffsets[TrampolineMarios::UPPER_FLOOR], 0, 1);
        Math::stepFx<s32>(doorOffsets[TrampolineMarios::LOWER_FLOOR], DOOR_WIDTH, 1);
    } else {
        Math::stepFx<s32>(doorOffsets[TrampolineMarios::UPPER_FLOOR], DOOR_WIDTH, 1);
        Math::stepFx<s32>(doorOffsets[TrampolineMarios::LOWER_FLOOR], 0, 1);
    }
}

void TrampolineTime::updateHeight()
{
    s32 level = TrampolineMarios::score / MARIOS_PER_LEVEL;
    s32 lastLevel = score;
    TrampolineMarios::setHeight(height);
    TrampolineMarios::setSpeed(level * FX32(0.0625) + FX32(1));
    if (lastLevel != level) {
        setScore(level);
        if (nextHeight < HIGHEST_FLOORS) {
            shakeTimer = SHAKE_TIME;
            Sound::playGameSFX(Sound::SFX_MGS_TGRNDUP);
        }
    }
    if (Math::stepFx<s32>(shakeTimer, 0, 1)) {
        if (height == nextHeight) {
            nextHeight = level * 8 + LOWEST_FLOORS;
            nextHeight = MATH_MIN(nextHeight, HIGHEST_FLOORS);
        }
        Math::stepFx<s32>(height, nextHeight, 2);
        shake = 0;
    } else {
        shake = (shakeTimer & 2) >> 1;
    }
}

void TrampolineTime::startPlaying()
{
    timer = 30;
    canDraw = true;
    arrow.show(openDoor);
    drawingSound = 0;
    Sound::playGameSFX(Sound::SFX_MGS_GOLDOR);
    updateState = &TrampolineTime::updatePlaying;
}

void TrampolineTime::updateFloorLine()
{
    Trampoline::updateAll();
    timer--;
    if (timer == 0) {
        showPauseHint();
        MIi_CpuClear16(0, G2_GetBG3CharPtr(), LINE_TILES_SIZE);
        Trampoline::placeFloor();
        Sound::playSFXAt(Sound::SFX_MGS_TRPOL2, FX32(8));
        startPlaying();
        return;
    }
    fx32 left = FX_Div(FX32(timer), FX32(FLOOR_LINE_TIME));
    fx32 x = FLOOR_LINE_LEFT * left + FLOOR_LINE_RIGHT * (FX32(1) - left);
    Vec2s last = lineEnd;
    lineEnd.x = x >> 12;
    lineEnd.y = FLOOR_LINE_Y;
    lineEnd.y += (s32)((Net::getRandom12() - 0x800) * 4) >> 12;
    drawLine(last.x, last.y, lineEnd.x, lineEnd.y, LINE_COLOR, FLOOR_LINE_SIZE);
    drawingSound = Sound::runSound(drawingSound, Sound::SFX_ARCHIVE, Sound::SFX_MGS_MAKETRP, Sound::SET_PITCH, 0,
                                   Sound::getPan(x), 0, 0);
}

void TrampolineTime::startFloorLine()
{
    timer = FLOOR_LINE_TIME;
    lineStart.x = FLOOR_LINE_LEFT;
    lineStart.y = FLOOR_LINE_Y;
    lineEnd.x = FLOOR_LINE_LEFT;
    lineEnd.y = FLOOR_LINE_Y;
    drawingSound = 0;
    updateState = &TrampolineTime::updateFloorLine;
}

bool TrampolineTime::isEndingDone(s32 step)
{
    MissMarks::start(0, trampolineMissedPictures);
    return true;
}

void TrampolineTime::restart(s32 step)
{
    G2_SetBlendAlpha(GX_PLANE_BG0, GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ | GX_PLANE_BACKDROP, 16, 16);
    lineStart = zeroVec2s;
    lineEnd = zeroVec2s;
    releaseDoors();
    setScore(0);
    fx32 rest = FX32((s32)score % 5) / 4;
    height = FX_Mul(FX32(1) - rest, LOWEST_FLOORS) + FX_Mul(rest, HIGHEST_FLOORS);
    nextHeight = height;
    shakeTimer = 0;
    TrampolineMarios::start(score, height);
    Trampoline::removeAll();
    DoorScores::removeAll();
    MissMarks::start(0, trampolineMissedPictures);
    arrow.hide();
    canDraw = false;
    picture3DHidden = false;
    doorTimer = ((s32)(Net::getRandom12() * DOOR_TIME) >> 12) + DOOR_TIME;
    blinkTimer = 0;
    lampOn = true;
    doorOffsets[TrampolineMarios::UPPER_FLOOR] = 0;
    doorOffsets[TrampolineMarios::LOWER_FLOOR] = 0;
    setOpenDoor(TrampolineMarios::UPPER_FLOOR);
    MIi_CpuClear16(0, G2_GetBG3CharPtr(), LINE_TILES_SIZE);
    startFloorLine();
}

s32 TrampolineTime::onCreate()
{
    height = LOWEST_FLOORS;
    nextHeight = height;
    loadBackground();
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    G3X_SetFog(false, false, 2, 0x1000);
    G3X_AlphaBlend(true);
    G2_SetBG0Priority(1);

    fx32 distance = FX_Div(FX32(GX_LCD_HEIGHT), FX_Sin(2 * HALF_FIELD_OF_VIEW));
    cameras[0].target.x = 0;
    cameras[0].target.y = -FX32(100);
    cameras[0].target.z = 0;
    cameras[0].position.x = 0;
    cameras[0].position.y = 0;
    cameras[0].position.z = distance;
    cameras[0].halfFieldOfView = HALF_FIELD_OF_VIEW;
    cameras[0].apply();
    cameras[1].target.x = 0;
    cameras[1].target.y = FX32(130);
    cameras[1].target.z = 0;
    cameras[1].position.x = 0;
    cameras[1].position.y = 0;
    cameras[1].position.z = distance;
    cameras[1].halfFieldOfView = HALF_FIELD_OF_VIEW;
    cameras[1].apply();

    if (!TrampolineMarios::create(marios, TRAMPOLINE_MARIOS))
        return 0;
    DoorScores::setup(doorScores, DOOR_SCORES);
    Trampoline::loadTexture();
    setScreenGap(16);
    restart(-1);
    return 1;
}

void TrampolineTime::loadBackground()
{
    void* tiles = FS::loadExtFile(FILE_TRAMPOLINE_TILES);
    void* screen = FS::loadExtFile(FILE_TRAMPOLINE_SCREEN);
    void* palette = FS::loadExtFile(FILE_TRAMPOLINE_PALETTE);
    void* spriteTiles = FS::loadExtFile(FILE_TRAMPOLINE_SPRITE_TILES);
    void* spritePalette = FS::loadExtFile(FILE_TRAMPOLINE_SPRITE_PALETTE);
    G2_SetBG2Priority(2);
    G2_SetBG2Control(GX_BGCNT(2, 0, 17, 4, 0));
    G2_BG2Mosaic(false);
    MIi_CpuClear16(0, G2_GetBG2CharPtr(), 0x4000);
    MI_UncompressLZ16(tiles, (u8*)G2_GetBG2CharPtr() + 0x4C00);
    MI_UncompressLZ16(screen, G2_GetBG2ScrPtr());
    GX_LoadBGPltt(palette, 0x120, 0xE0);
    G2_SetBG3Priority(1);
    G2_SetBG3Control(GX_BGCNT(0, 0, 19, 6, 0));
    G2_BG3Mosaic(false);
    MI_UncompressLZ16(spriteTiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(spritePalette, 0, 0x60);
    FS::unloadFile(tiles);
    FS::unloadFile(screen);
    FS::unloadFile(palette);
    FS::unloadFile(spriteTiles);
    FS::unloadFile(spritePalette);
    setupLines(LINE_BG);
}

Object* TrampolineTime::create()
{
    return new TrampolineTime;
}

DoorScore::DoorScore()
{
}

}

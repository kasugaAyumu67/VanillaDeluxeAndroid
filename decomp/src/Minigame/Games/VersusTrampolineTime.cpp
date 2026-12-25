// ov129
#include "Minigame/Games/VersusTrampolineTime.hpp"
#include "Math/Math.hpp"
#include "Minigame/Fader.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
#include "System/Touch.hpp"

namespace Minigame {

// The files are those of the game for one, but for the arrangement of the background.
#define FILE_TRAMPOLINE_TILES 0xDA01
#define FILE_TRAMPOLINE_PALETTE 0xDA02
#define FILE_VERSUS_TRAMPOLINE_SCREEN 0xDA03
#define FILE_TRAMPOLINE_SPRITE_PALETTE 0xDA04
#define FILE_TRAMPOLINE_SPRITE_TILES 0xDA05

#define BACKGROUND_TILES_START 0x4C00
#define BACKGROUND_PALETTE_START 0x120
#define BACKGROUND_PALETTE_SIZE 0xE0
#define LINE_TILES_SIZE 0x6000              // a tile for each place
#define LINE_PALETTE 1
#define LINE_COLOR 2
#define LINE_SIZE 4

#define MIDDLE_DISTANCE 36                  // pixels from the middle between the sides to the edges of the screens
#define EDGE 24                             // lines there aren't trampolines
#define WAIT_TIME 90
#define MARIO_INTERVAL 600
#define HALF_FIELD_OF_VIEW 0x400
#define CAMERA_Y FX32(134)                  // to both sides of the middle
#define ALMOST_ONE 0xFF8                    // the light vector's numbers have only 10 bits

static const u16 versusLineColors[16] = { 0, 0, 0x7FFF };

BOOL VersusTrampolineTime::fading = true;

static u32 versusTrampolineTimeArchives[] = {
    FS::Archive::ARCHIVE_MG_MARIO_MODEL, FS::Archive::ARCHIVE_MG_TRAMPOLINE, FS::Archive::ARCHIVE_END
};

GameProfile versusTrampolineTimeProfile = {
    VersusTrampolineTime::create, SCENE_VS_TRAMPOLINE_TIME, SCENE_VS_TRAMPOLINE_TIME, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_MINIVOCAL, versusTrampolineTimeArchives
};

static u32 versusLinePixels;

VersusTrampolineTime::~VersusTrampolineTime()
{
}

// ---------------------------------------------------------------- "Missed"

void VersusTrampolineTime::showMissed(const Vec2& position, s16 number)
{
    ((VersusTrampolineTime*)current)->missedTextPool.spawn(position, number);
}

void VersusTrampolineTime::MissedText::draw()
{
    fx32 offset = FX_Mul(swing, FX_SinIdx((u16)angle));
    drawPictureOnBoth(trampolineMissedPictures[number], ((position.x + offset) >> 12) + 23, position.y >> 12, OWN_PALETTE,
                      OWN_PRIORITY);
}

void VersusTrampolineTime::MissedText::update()
{
    if (Math::step<s16>(timer, 0, 1)) {
        if (number == TRAMPOLINE_MARIO_MISSES - 1)
            return;                     // the last one stays, but doesn't move anymore
        remove();
        used = false;
        return;
    }
    angle += 0x200;
    swing = FX_Mul(swing, swingFactor);
    if (position.y > 0)
        velocity.y -= FX32(0.015625);
    else
        velocity.y += FX32(0.015625);
    Math::stepFx<fx32>(swingFactor, FX32(0.5), 16);
    position.x += velocity.x;
    position.y += velocity.y;
}

// It rises from the lower edge of the lower screen or sinks from the upper edge of the upper one.
void VersusTrampolineTime::MissedText::setup(Vec2 position_, s16 number_)
{
    position.x = position_.x;
    position.y = position_.y;
    position.x = Math::atMost(Math::atLeast(position.x, FX32(32)), FX32(224));
    if (position.y <= 0) {
        velocity.x = 0;
        velocity.y = FX32(0.25);
    } else {
        velocity.x = 0;
        velocity.y = -FX32(0.25);
    }
    angle = 0;
    swingFactor = FX32(1);
    swing = FX32(48);
    number = number_;
    used = true;
    timer = 90;
}

// ---------------------------------------------------------------- the sides and their lines

bool VersusTrampolineTime::isOpponent(s32 player)
{
    if (Net::localAid & 1)
        return (player & 1) == 0;
    return (player & 1) != 0;
}

s32 VersusTrampolineTime::getSide(s32 player)
{
    return player & 1;
}

void VersusTrampolineTime::drawDot(s32 x, s32 y, s32 color, s32 size)
{
    s32 half = size / 2;
    u8* tiles;
    if (y < 0) {
        tiles = (u8*)G2_GetBG1CharPtr();
        y += GX_LCD_HEIGHT;
    } else {
        tiles = (u8*)G2_GetBG3CharPtr();
    }
    for (s32 row = 0; row < size; row++) {
        for (s32 column = 0; column < size; column++) {
            s32 pixelX = x - half + column;
            s32 pixelY = y - half + row;
            if (pixelX < 0 || pixelX >= GX_LCD_WIDTH || pixelY < 0 || pixelY >= GX_LCD_HEIGHT)
                continue;

            // The video memory can't be written in bytes.
            u8* line = tiles + (pixelX / 8 + pixelY / 8 * (GX_LCD_WIDTH / 8)) * 32 + (pixelY & 7) * sizeof(u32);
            MIi_CpuCopy32(line, &versusLinePixels, sizeof(u32));
            s32 shift = (pixelX & 7) * 4;
            versusLinePixels = (versusLinePixels & ~(0xF << shift)) | color << shift;
            MIi_CpuCopy32(&versusLinePixels, line, sizeof(u32));
        }
    }
}

void VersusTrampolineTime::setupLines()
{
    drawsOnBoth = true;
    drawingBG = 1;
    u16 tile = LINE_PALETTE << 12;
    u16* lowerScreen = (u16*)G2_GetBG3ScrPtr();
    u16* upperScreen = (u16*)G2_GetBG1ScrPtr();
    void* lowerTiles = G2_GetBG3CharPtr();
    void* upperTiles = G2_GetBG1CharPtr();
    for (s32 i = 0; i < 0x300; i++) {
        MIi_CpuClear16(tile, lowerScreen++, sizeof(u16));
        MIi_CpuClear16(tile, upperScreen++, sizeof(u16));
        tile++;
    }
    MIi_CpuClear16(0, lowerTiles, LINE_TILES_SIZE);
    MIi_CpuClear16(0, upperTiles, LINE_TILES_SIZE);
    GX_LoadBGPltt(versusLineColors, LINE_PALETTE * 0x20, sizeof(versusLineColors));
}

bool VersusTrampolineTime::beginFrame()
{
    if (!VersusGame::beginFrame())
        return false;
    if (Scene::currentFader->isFadedIn())
        fading = false;
    else if (Scene::currentFader->isFading())
        fading = true;
    if (fading)
        return false;
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED) || !lineDone[i])
            continue;
        if ((lineStarts[i].x < EDGE && lineEnds[i].x < EDGE)
            || (lineStarts[i].x > GX_LCD_WIDTH - EDGE && lineEnds[i].x > GX_LCD_WIDTH - EDGE)) {
            Sound::playSFX(Sound::SFX_SYS_BUZZER);
        } else {
            Vec2s start = lineStarts[i];
            Vec2s end = lineEnds[i];
            if (placeTrampoline(&start, &end, i)) {
                unk29F4 += FX32(0.03125);
                Sound::playSFXAt(Sound::SFX_MGS_TRPOL2, (lineStarts[i].x + lineEnds[i].x) << 11);
            } else {
                Sound::playSFX(Sound::SFX_SYS_BUZZER);
            }
        }
        // With more than two players this also wipes away what the other one of the side is drawing.
        if (isOpponent(i))
            MIi_CpuClear16(0, G2_GetBG1CharPtr(), LINE_TILES_SIZE);
        else
            MIi_CpuClear16(0, G2_GetBG3CharPtr(), LINE_TILES_SIZE);
        drawing[i] = false;
        lineDone[i] = false;
    }
    return true;
}

bool VersusTrampolineTime::onVBlank()
{
    return VersusGameDouble3D::onVBlank();
}

// The background is as high as both screens; each has its own lines.
bool VersusTrampolineTime::commitFrame()
{
    if (!VersusGameDouble3D::commitFrame())
        return false;
    if (screen3D == ON_LOWER) {
        visiblePlanes |= GX_PLANE_BG1;
        visiblePlanes &= ~GX_PLANE_BG3;
        setBG2Offset(0, 0);
        G2_SetBG2Offset(0, 0);
    } else {
        visiblePlanes &= ~GX_PLANE_BG1;
        visiblePlanes |= GX_PLANE_BG3;
        setBG2Offset(0, GX_LCD_HEIGHT);
        G2_SetBG2Offset(0, GX_LCD_HEIGHT);
    }
    return true;
}

bool VersusTrampolineTime::placeTrampoline(Vec2s* start, Vec2s* end, s32 player)
{
    start->y += MIDDLE_DISTANCE;
    end->y += MIDDLE_DISTANCE;
    s32 side = VersusTrampoline::UPRIGHT;
    if (getSide(player) != VersusTrampoline::UPRIGHT) {
        side = VersusTrampoline::UPSIDE_DOWN;
        start->x = GX_LCD_WIDTH - start->x;
        start->y = -start->y;
        end->x = GX_LCD_WIDTH - end->x;
        end->y = -end->y;
    }
    Vec2s first = *start;
    Vec2s second = *end;
    return VersusTrampoline::place(&first, &second, side) != NULL;
}

// ---------------------------------------------------------------- the scene

s32 VersusTrampolineTime::onDestroy()
{
    return true;
}

// Mario's heads: how many the opponents can still miss on the upper screen, on the lower one the own side.
s32 VersusTrampolineTime::onRender()
{
    missedTextPool.draw();

    Vec3 light(0, 0, -ALMOST_ONE);
    light.applyRotYZ(-0x4000);
    G3_LightVector(0, light.x, light.y, light.z);
    G3_LightColor(0, GX_COLOR_WHITE);
    G3_LightColor(1, GX_COLOR_WHITE);

    if (screen3D == ON_UPPER) {
        s32 x = 110;
        s32 left;
        if (getSide(Net::localAid) != VersusTrampoline::UPRIGHT)
            left = VersusTrampolineMarios::missesLeft[VersusTrampoline::UPRIGHT];
        else
            left = VersusTrampolineMarios::missesLeft[VersusTrampoline::UPSIDE_DOWN];
        for (s32 i = 0; i < TRAMPOLINE_MARIO_MISSES; i++) {
            if (i >= left)
                drawSpriteOnUpper(pictures[CROSS], x, 12, NULL);
            else
                drawPictureOnUpper(trampolineMarioPicture, x, 12, OWN_PALETTE, OWN_PRIORITY);
            x += 18;
        }
    } else {
        s32 x = 110;
        s32 left;
        if (getSide(Net::localAid) != VersusTrampoline::UPRIGHT)
            left = VersusTrampolineMarios::missesLeft[VersusTrampoline::UPSIDE_DOWN];
        else
            left = VersusTrampolineMarios::missesLeft[VersusTrampoline::UPRIGHT];
        for (s32 i = 0; i < TRAMPOLINE_MARIO_MISSES; i++) {
            if (i >= left)
                drawSpriteOnLower(pictures[CROSS], x, 180, NULL);
            else
                drawPictureOnLower(trampolineMarioPicture, x, 180, OWN_PALETTE, OWN_PRIORITY);
            x += 18;
        }
    }

    if (!picture3DHidden) {
        VersusTrampolineMarios::draw();
        VersusTrampoline::drawAll();
    }
    return true;
}

s32 VersusTrampolineTime::onUpdate()
{
    missedTextPool.update();
    (this->*updateState)();
    updateLines();
    return true;
}

void VersusTrampolineTime::updateLines()
{
    if (!canDraw)
        return;
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        if (lineDone[i]) {
            drawing[i] = false;
            continue;
        }
        const Touch::State& touch = Touch::consoles[i];
        if (Touch::isPressed(touch)) {
            lineEnds[i].x = touch.x;
            lineStarts[i].x = lineEnds[i].x;
            lineEnds[i].y = touch.y;
            lineStarts[i].y = lineEnds[i].y;
            drawing[i] = true;
            drawingSound = 0;
        }
        if (drawing[i] != true)
            continue;
        if (touch.down) {
            u8 x = touch.x;
            u8 y = touch.y;
            s16 lastX;
            s16 lastY;
            s16 newX;
            s16 newY;
            if (isOpponent(i)) {
                lastX = GX_LCD_WIDTH - 1 - lineEnds[i].x;
                lastY = -1 - lineEnds[i].y;
                newX = GX_LCD_WIDTH - 1 - x;
                newY = -1 - y;
            } else {
                lastX = lineEnds[i].x;
                lastY = lineEnds[i].y;
                newX = x;
                newY = y;
            }
            drawLine(lastX, lastY, newX, newY, LINE_COLOR, LINE_SIZE);
            lineEnds[i].x = x;
            lineEnds[i].y = y;
            // The game mixes up the pitch and the pan, as in the game for one.
            drawingSound = Sound::runSound(drawingSound, Sound::SFX_ARCHIVE, Sound::SFX_MGS_MAKETRP, Sound::SET_PITCH, 0,
                                           Sound::getPan(FX32(lineEnds[i].x)), 0, 0);
        } else if (touch.changed) {
            lineDone[i] = true;
        }
    }
}

// ---------------------------------------------------------------- the states

void VersusTrampolineTime::updateOver()
{
}

void VersusTrampolineTime::updateLeaving()
{
    VersusTrampolineMarios::update();
    if (!Math::stepFx<s32>(timer, 0, 1) || !VersusTrampolineMarios::areAllHidden())
        return;
    if (getSide(Net::localAid) != VersusTrampoline::UPRIGHT) {
        if (VersusTrampolineMarios::missesLeft[VersusTrampoline::UPSIDE_DOWN] != 0)
            startEndSequence(VersusEndSequence::WIN);
        else
            startEndSequence(VersusEndSequence::LOSE_2);
    } else {
        if (VersusTrampolineMarios::missesLeft[VersusTrampoline::UPRIGHT] != 0)
            startEndSequence(VersusEndSequence::WIN);
        else
            startEndSequence(VersusEndSequence::LOSE_2);
    }
    updateState = &VersusTrampolineTime::updateOver;
}

void VersusTrampolineTime::startLeaving()
{
    VersusTrampolineMarios::leaveAll();
    Sound::lowerMusic();
    timer = WAIT_TIME;
    updateState = &VersusTrampolineTime::updateLeaving;
}

void VersusTrampolineTime::updatePlaying()
{
    VersusTrampoline::updateAll();
    VersusTrampolineMarios::update();
    if (Math::stepFx<s32>(timer, 0, 1) && VersusTrampolineMarios::count < MARIO_COUNT) {
        VersusTrampolineMarios::startNext();
        timer = MARIO_INTERVAL;
    }
    if (VersusTrampolineMarios::missesLeft[VersusTrampoline::UPSIDE_DOWN] == 0
        || VersusTrampolineMarios::missesLeft[VersusTrampoline::UPRIGHT] == 0) {
        canDraw = false;
        startLeaving();
    }
}

void VersusTrampolineTime::startPlaying()
{
    timer = MARIO_INTERVAL;
    canDraw = true;
    VersusTrampolineMarios::start();
    updateState = &VersusTrampolineTime::updatePlaying;
}

void VersusTrampolineTime::updateWaiting()
{
    timer--;
    if (timer == 0)
        startPlaying();
}

void VersusTrampolineTime::startWaiting()
{
    timer = WAIT_TIME;
    unk29F4 = FX32(1);
    updateState = &VersusTrampolineTime::updateWaiting;
}

bool VersusTrampolineTime::isEndingDone(s32 step)
{
    return true;
}

void VersusTrampolineTime::restart(s32 step)
{
    G2_SetBlendAlpha(GX_PLANE_BG0, GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_BACKDROP, 16, 16);
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        lineStarts[i].x = 0;
        lineStarts[i].y = 0;
        lineEnds[i].x = 0;
        lineEnds[i].y = 0;
        drawing[i] = false;
        lineDone[i] = false;
    }
    setScore(0);
    VersusTrampolineMarios::reset();
    VersusTrampolineMarios::count = 1;
    VersusTrampoline::removeAll();
    missedTextPool.clear();
    canDraw = false;
    picture3DHidden = false;
    MIi_CpuClear16(0, G2_GetBG3CharPtr(), 2 * LINE_TILES_SIZE);
    startWaiting();
}

s32 VersusTrampolineTime::onCreate()
{
    loadBackground();
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    G3X_SetFog(false, false, 2, 0x1000);
    G3X_AlphaBlend(true);
    G2_SetBG0Priority(1);

    fx32 distance = FX_Div(FX32(GX_LCD_HEIGHT), FX_Sin(2 * HALF_FIELD_OF_VIEW));
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        Camera* lower = getLowerCamera(i);
        Camera* upper = getUpperCamera(i);
        if (getSide(i) == VersusTrampoline::UPRIGHT) {
            lower->target.x = 0;
            lower->target.y = -CAMERA_Y;
            lower->target.z = 0;
            lower->position.x = 0;
            lower->position.y = 0;
            lower->position.z = distance;
            lower->halfFieldOfView = HALF_FIELD_OF_VIEW;
            lower->apply();
            upper->target.x = 0;
            upper->target.y = CAMERA_Y;
            upper->target.z = 0;
            upper->position.x = 0;
            upper->position.y = 0;
            upper->position.z = distance;
            upper->halfFieldOfView = HALF_FIELD_OF_VIEW;
            upper->apply();
        } else {
            lower->target.x = 0;
            lower->target.y = CAMERA_Y;
            lower->target.z = 0;
            lower->position.x = 0;
            lower->position.y = 0;
            lower->position.z = distance;
            lower->halfFieldOfView = HALF_FIELD_OF_VIEW;
            lower->up.x = 0;
            lower->up.y = -FX32(1);
            lower->up.z = 0;
            lower->apply();
            upper->target.x = 0;
            upper->target.y = -CAMERA_Y;
            upper->target.z = 0;
            upper->position.x = 0;
            upper->position.y = 0;
            upper->position.z = distance;
            upper->halfFieldOfView = HALF_FIELD_OF_VIEW;
            upper->up.x = 0;
            upper->up.y = -FX32(1);
            upper->up.z = 0;
            upper->apply();
        }
    }

    if (!VersusTrampolineMarios::create(marios, MARIO_COUNT))
        return false;
    VersusTrampoline::init(trampolines, VERSUS_TRAMPOLINES);
    missedTextPool.setup(missedTexts, sizeof(MissedText), MISSED_TEXT_COUNT);
    setScreenGap(16);
    restart(VersusEndSequence::NONE);
    return true;
}

void VersusTrampolineTime::loadBackground()
{
    void* spriteTiles = FS::loadExtFile(FILE_TRAMPOLINE_SPRITE_TILES);
    void* spritePalette = FS::loadExtFile(FILE_TRAMPOLINE_SPRITE_PALETTE);
    void* tiles = FS::loadExtFile(FILE_TRAMPOLINE_TILES);
    void* screen = FS::loadExtFile(FILE_VERSUS_TRAMPOLINE_SCREEN);
    void* palette = FS::loadExtFile(FILE_TRAMPOLINE_PALETTE);
    G2_SetBG2Priority(2);
    G2_SetBG2Control(GX_BGCNT(2, 0, 0, 2, 0));
    G2_BG2Mosaic(false);
    MIi_CpuClear16(0, G2_GetBG2CharPtr(), BACKGROUND_TILES_START);
    MI_UncompressLZ16(tiles, (u8*)G2_GetBG2CharPtr() + BACKGROUND_TILES_START);
    MI_UncompressLZ16(screen, G2_GetBG2ScrPtr());
    GX_LoadBGPltt(palette, BACKGROUND_PALETTE_START, BACKGROUND_PALETTE_SIZE);
    G2_SetBG1Priority(1);
    G2_SetBG1Control(GX_BGCNT(0, 0, 4, 4, 0));
    G2_SetBG3Priority(1);
    G2_SetBG3Control(GX_BGCNT(0, 0, 6, 6, 0));
    G2_BG3Mosaic(false);
    MI_UncompressLZ16(spriteTiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(spritePalette, 0, 0x60);
    FS::unloadFile(tiles);
    FS::unloadFile(screen);
    FS::unloadFile(palette);
    FS::unloadFile(spriteTiles);
    FS::unloadFile(spritePalette);
    setupLines();
}

Object* VersusTrampolineTime::create()
{
    return new VersusTrampolineTime();
}

}

// ov128
#include "Minigame/Games/BalloonRacing.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/BlowDetector.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
#include "System/Heap.hpp"

// The Yoshi and its balloons are in BalloonRacingYoshi.cpp.
namespace Minigame {

// The files of vs_balloon_fight.
#define FILE_SPRITE_TILES 0xE300
#define FILE_SPRITE_PALETTE 0xE301
#define FILE_SKY_MAP 0xE302                     // BG3: three files for the parts of the course, from the top
#define FILE_CLOUD_TILES 0xE305
#define FILE_CLOUD_PALETTE 0xE306
#define FILE_CLOUD_MAP 0xE307                   // BG2: the same
#define FILE_SKY_TILES 0xE30A
#define FILE_SKY_PALETTE 0xE30B
#define FILE_FRONT_MAP 0xE30C                   // BG0: the same, with BG2's tiles

#define MAPS_OFFSET 0x8000                      // behind BG3's tiles: the maps of all parts, from BG3's to BG0's
#define MAP_PART_SIZE 0x1000

#define START_SCROLL FX32(608)
#define SCREENS_DISTANCE 224                    // from the top of the upper screen to that of the lower one
#define ROW_SHIFT 15                            // 8 pixels
#define ROWS_AHEAD 27
#define ROWS_BEHIND (-3)

#define RACE_SECONDS 20
#define SECOND_FRAMES 60
#define PROMPT_FRAMES 180                       // without blowing
#define PROMPT_BLINK_FRAMES 30

#define MICROPHONE_BUFFER_SIZE 0x400

static const u32 balloonRacingArchives[] = { FS::Archive::ARCHIVE_VS_BALLOON_FIGHT, FS::Archive::ARCHIVE_END };
GameProfile balloonRacingProfile = {
    BalloonRacing::create, SCENE_BALLOON_RACING, SCENE_BALLOON_RACING, GameScene::MUSIC_STARTS_OVER, Sound::BGM_MINIMUTEKI,
    balloonRacingArchives
};

const BalloonRacing::StateFunction BalloonRacing::stateFunctions[] = {
    &BalloonRacing::updateStart,
    &BalloonRacing::updateCountdownState,
    &BalloonRacing::updateRace,
    &BalloonRacing::updateEnd
};

const BalloonRacing::FlyGuyFunction BalloonRacing::flyGuyFunctions[] = {
    &BalloonRacing::updateWaiting,
    &BalloonRacing::updateFlying,
    &BalloonRacing::updateLookingAround,
    &BalloonRacing::updateCircling
};

// ---------------------------------------------------------------- "Blow!"

void BalloonRacing::updateBlowPrompt()
{
    if (!blowPrompt.active)
        return;
    if (!blowPrompt.showing) {
        if (blow != 0) {
            blowPrompt.timer = 0;
            return;
        }
        blowPrompt.timer++;
        if (blowPrompt.timer >= PROMPT_FRAMES) {
            blowPrompt.timer = 0;
            blowPrompt.showing = true;
            blowPrompt.visible = true;
            blowPrompt.on = true;
            blowPrompt.ending = false;
            setBannerVisible(Banner::BLOW, blowPrompt.visible);
        }
        return;
    }
    blowPrompt.blinkTimer++;
    if (blowPrompt.blinkTimer >= PROMPT_BLINK_FRAMES) {
        blowPrompt.blinkTimer = 0;
        blowPrompt.on = !blowPrompt.on;
        blowPrompt.visible = !blowPrompt.visible;
        setBannerVisible(Banner::BLOW, blowPrompt.visible);
    }
    if (blow != 0)
        blowPrompt.ending = true;
    if (blowPrompt.ending && !blowPrompt.on) {
        blowPrompt.showing = false;
        blowPrompt.visible = false;
        setBannerVisible(Banner::BLOW, blowPrompt.visible);
    }
}

void BalloonRacing::startBlowPrompt()
{
    blowPrompt.active = true;
    blowPrompt.showing = false;
    blowPrompt.timer = 90;
    showBanner(Banner::BLOW, 128, 96, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
    setBannerVisible(Banner::BLOW, blowPrompt.visible);
}

void BalloonRacing::stopBlowPrompt()
{
    blowPrompt.active = false;
    blowPrompt.showing = false;
    blowPrompt.visible = false;
}

// ---------------------------------------------------------------- the wings at the goal

void BalloonRacing::drawWings()
{
    if (layers[2].y >> 12 >= 160)
        return;
    for (s32 i = 0; i < WING_COUNT; i++) {
        if (wings[i].visible) {
            drawPicture(TOP_SCREEN, wingPicture, wings[i].x >> 12, (wings[i].y - layers[2].y) >> 12, OWN_PALETTE,
                        OWN_PRIORITY, FX32(1), FX32(1), u16(wings[i].angle), OWN_MODE);
        }
    }
}

void BalloonRacing::updateWings()
{
    for (s32 i = 0; i < WING_COUNT; i++) {
        Wing& wing = wings[i];
        if (wing.turnsBack) {
            wing.angle -= 0x80;
            if (wing.angle <= -0x1000) {
                wing.angle = -0x1000;
                wing.turnsBack = false;
            }
        } else {
            wing.angle += 0x80;
            if (wing.angle >= 0x1000) {
                wing.angle = 0x1000;
                wing.turnsBack = true;
            }
        }
    }
}

void BalloonRacing::startWings()
{
    static const s32 places[WING_COUNT] = { 48, 112, 176 };

    for (s32 i = 0; i < WING_COUNT; i++) {
        Wing& wing = wings[i];
        if (!wing.active) {
            wing.active = true;
            wing.visible = true;
            wing.x = places[i] << 12;
            wing.y = FX32(104);
            wing.unk12 = 0;
            wing.angle = 0;
            wing.turnsBack = false;
        }
    }
}

void BalloonRacing::clearWings()
{
    for (s32 i = 0; i < WING_COUNT; i++) {
        wings[i].active = false;
        wings[i].visible = false;
    }
}

// ---------------------------------------------------------------- the time

void BalloonRacing::drawTimer()
{
    if (!timer.visible)
        return;
    s32 x = timer.x >> 12;
    s32 y = timer.y >> 12;
    drawSpriteOnBoth(pictures[TIME], x - 40, y, NULL);
    x -= 8;
    if (timer.seconds >= 10)
        x += 4;
    drawNumber(x, y, timer.seconds, ON_BOTH, 0, CENTERED, YELLOW_DIGITS);
    x += 16;
    if (timer.seconds >= 10)
        x += 4;
    drawSpriteOnBoth(pictures[MINUTE], x, y, NULL);
    s32 hundredths = timer.frames * 100 / SECOND_FRAMES;
    s32 tenths = 0;
    while (hundredths >= 10) {
        hundredths -= 10;
        tenths++;
    }
    if (timer.frames == 0) {
        tenths = 0;
        hundredths = 0;
    }
    x += 16;
    drawNumber(x, y, tenths, ON_BOTH, 0, CENTERED, YELLOW_DIGITS);
    x += 16;
    drawNumber(x, y, hundredths, ON_BOTH, 0, CENTERED, YELLOW_DIGITS);
    drawSpriteOnBoth(pictures[SECOND], x + 12, y, NULL);
}

// It ticks once a second, twice in the last ten and four times in the last three.
void BalloonRacing::updateTimer()
{
    if (!timer.active)
        return;
    if (timer.framesLeft != 0) {
        timer.framesLeft--;
        if (timer.framesLeft == 0) {
            timer.visible = false;
            timer.active = false;
            timer.frames = 0;
            timer.seconds = 0;
        }
    }
    s32 seconds = timer.framesLeft / SECOND_FRAMES;
    s32 frames = timer.framesLeft % SECOND_FRAMES;
    if (seconds <= 10 && timer.y < FX32(16)) {
        timer.y += timer.velocity;
        if (timer.velocity < FX32(5))
            timer.velocity += 0x200;
    }
    if (seconds < 3) {
        if (frames % (SECOND_FRAMES / 4) == 0)
            Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
    } else if (seconds <= 10) {
        if (frames % (SECOND_FRAMES / 2) == 0)
            Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
    } else {
        if (frames % SECOND_FRAMES == 0)
            Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
    }
    timer.seconds = seconds;
    timer.frames = frames;
}

void BalloonRacing::startTimer()
{
    timer.visible = true;
    timer.active = true;
    timer.framesLeft = RACE_SECONDS * SECOND_FRAMES;
    timer.seconds = RACE_SECONDS;
    timer.frames = 0;
    timer.x = FX32(128);
    timer.y = -FX32(208);
    timer.velocity = FX32(2);
}

void BalloonRacing::clearTimer()
{
    timer.visible = false;
    timer.active = false;
}

// ---------------------------------------------------------------- the Fly Guys

void BalloonRacing::animateFlyGuy(s32 index)
{
    FlyGuy& flyGuy = flyGuys[index];
    flyGuy.animationTimer++;
    if (flyGuy.animationTimer < 4)
        return;
    flyGuy.animationTimer = 0;
    flyGuy.animationFrame++;
    if (flyGuy.animationFrame >= 3)
        flyGuy.animationFrame = 0;
}

void BalloonRacing::updateCircling(s32 index)
{
    FlyGuy& flyGuy = flyGuys[index];
    flyGuy.x = flyGuy.centerX + FX_Mul(FX_CosIdx(flyGuy.angle), FX32(112));
    flyGuy.y = flyGuy.centerY + (FX_Mul(FX_SinIdx(flyGuy.angle), FX32(112)) * 3 >> 2);
    flyGuy.angle += 0x40;
    flyGuy.facesRight = FX_CosIdx(flyGuy.angle) < 0;
}

void BalloonRacing::updateLookingAround(s32 index)
{
    FlyGuy& flyGuy = flyGuys[index];
    flyGuy.turnTimer++;
    if (flyGuy.turnTimer >= 32) {
        flyGuy.facesRight = !flyGuy.facesRight;
        flyGuy.turnTimer = 0;
    }
    if (flyGuy.timer != 0)
        flyGuy.timer--;
    else
        flyGuy.state = FlyGuy::WAITING;
}

void BalloonRacing::updateFlying(s32 index)
{
    FlyGuy& flyGuy = flyGuys[index];
    s32 x = flyGuy.x >> 12;
    if (!flyGuy.facesRight) {
        if (x < 48) {                           // slower near the side
            if (flyGuy.velocity < -FX32(0.21875))
                flyGuy.velocity += 0x10;
            if (flyGuy.velocity > -FX32(0.21875))
                flyGuy.velocity -= 0x20;
        } else if (flyGuy.velocity > -FX32(0.875)) {
            flyGuy.velocity -= 0x20;
        }
    } else {
        if (x >= 208) {
            if (flyGuy.velocity > FX32(0.21875))
                flyGuy.velocity -= 0x10;
            if (flyGuy.velocity < FX32(0.21875))
                flyGuy.velocity += 0x20;
        } else if (flyGuy.velocity < FX32(0.875)) {
            flyGuy.velocity += 0x20;
        }
    }

    bool atSide = false;
    flyGuy.x += flyGuy.velocity;
    x = flyGuy.x >> 12;
    if (x < 8) {
        atSide = true;
        flyGuy.x = FX32(8);
    }
    if (x > 248) {
        atSide = true;
        flyGuy.x = FX32(248);
    }
    if (!atSide)
        return;
    flyGuy.state = FlyGuy::WAITING;
    flyGuy.facesRight = !flyGuy.facesRight;
    flyGuy.timer = getRandomBelow(4) << 4;
}

void BalloonRacing::updateWaiting(s32 index)
{
    FlyGuy& flyGuy = flyGuys[index];
    if (flyGuy.timer != 0) {
        flyGuy.timer--;
    } else {
        flyGuy.state = FlyGuy::FLYING;
        flyGuy.velocity = 0;
    }
}

void BalloonRacing::drawFlyGuys()
{
    for (s32 i = 0; i < FLY_GUY_COUNT; i++) {
        const FlyGuy& flyGuy = flyGuys[i];
        if (flyGuy.visible) {
            drawPictureOnBoth(flyGuyPictures[flyGuy.color * 6 + (flyGuy.facesRight * 3 + flyGuy.animationFrame)],
                              flyGuy.x >> 12, ((flyGuy.y - layers[2].y) >> 12) - SCREENS_DISTANCE, OWN_PALETTE, OWN_PRIORITY);
        }
    }
}

void BalloonRacing::updateFlyGuys()
{
    for (s32 i = 0; i < FLY_GUY_COUNT; i++) {
        if (flyGuys[i].active) {
            (this->*flyGuyFunctions[flyGuys[i].state])(i);
            animateFlyGuy(i);
        }
    }
}

// Two for each height, and one of the two can circle around the middle.
void BalloonRacing::startFlyGuys()
{
    static const s32 circleX[4] = { 112, 0, -112, 0 };
    static const s32 circleY[4] = { 0, 84, 0, -84 };
    static const u16 angles[4] = { 0, 0x4000, 0x8000, 0xC000 };
    static const u8 facesRight[4] = { false, false, true, true };

    circlingCount = 0;
    s32 y = 224;
    for (s32 i = 0;; i += 2) {
        FlyGuy& first = flyGuys[i];
        first.active = true;
        first.visible = true;
        first.facesRight = !(getRandomBelow(8) & 1);
        u32 column = getRandomBelow(4);
        y += 80;
        first.x = (column * 48 + 56) << 12;
        first.y = y << 12;
        first.color = getRandomBelow(8) & 1 ? 3 : 0;
        first.animationFrame = 0;
        first.state = FlyGuy::WAITING;
        first.timer = 0;
        first.unk18 = 0;

        u32 random = getRandomBelow(8);
        if ((random == 1 || random == 3 || random == 6) && circlingCount == 0) {
            u32 place = getRandomBelow(4);
            first.centerX = FX32(128);
            first.centerY = y << 12;
            first.x = first.centerX + (circleX[place] << 12);
            first.y = first.centerY + (circleY[place] << 12);
            first.angle = angles[place];
            first.state = FlyGuy::CIRCLING;
            first.facesRight = facesRight[place];
            first.color = getRandomBelow(8) & 1 ? 1 : 2;
            circlingCount++;
        } else {
            circlingCount = 0;
        }

        FlyGuy& second = flyGuys[i + 1];
        second.active = true;
        second.visible = true;
        second.facesRight = !first.facesRight;
        second.x = (((column + getRandomBelow(3) + 1) & 3) * 48 + 56) << 12;
        second.y = y << 12;
        second.color = getRandomBelow(4);
        second.animationFrame = 0;
        second.state = FlyGuy::WAITING;
        second.timer = 0;
        second.unk18 = 0;
        if (y >= 640)
            break;
    }
}

void BalloonRacing::clearFlyGuys()
{
    for (s32 i = 0; i < FLY_GUY_COUNT; i++) {
        flyGuys[i].active = false;
        flyGuys[i].visible = false;
    }
}

// ---------------------------------------------------------------- the arrow above the Yoshi

void BalloonRacing::updateArrow()
{
    if (!arrow.active)
        return;
    arrow.y = (yoshis[0].y >> 12) - 32;
    arrow.timer++;
    if (arrow.timer < 32)
        return;
    arrow.timer = 0;
    arrow.blinks++;
    arrow.visible = !(arrow.blinks & 1);
    if (arrow.blinks >= 6)
        clearArrow();
}

void BalloonRacing::startArrow()
{
    arrow.active = true;
    arrow.visible = true;
    arrow.x = yoshis[0].x >> 12;
    arrow.y = (yoshis[0].y >> 12) - 32;
    arrow.timer = 0;
    arrow.blinks = 0;
}

void BalloonRacing::clearArrow()
{
    arrow.active = false;
    arrow.visible = false;
}

// ---------------------------------------------------------------- 3, 2, 1

void BalloonRacing::drawCountdown()
{
    if (countdown.active)
        drawLargeNumber(128, 96, countdown.seconds, ON_LOWER, 0, FX32(0.5), 0);
}

void BalloonRacing::updateCountdown()
{
    if (!countdown.active || countdown.seconds == 0)
        return;
    countdown.frames++;
    if (countdown.frames < SECOND_FRAMES)
        return;
    countdown.frames = 0;
    countdown.seconds--;
    if (countdown.seconds == 0) {
        countdown.active = false;
        countdown.visible = false;
        stateTimer = 0;
        showBanner(Banner::START, 128, 96, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_0);
    } else {
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
    }
}

void BalloonRacing::startCountdown()
{
    countdown.active = true;
    countdown.visible = true;
    countdown.seconds = 3;
    countdown.frames = 0;
    Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
}

void BalloonRacing::clearCountdown()
{
    countdown.active = false;
    countdown.visible = false;
}

// ---------------------------------------------------------------- the background

inline void BalloonRacing::setScroll()
{
    setBG0Offset(0, layers[0].y >> 12);
    setBG2Offset(0, layers[1].y >> 12);
    setBG3Offset(0, layers[2].y >> 12);
    setSubBG0Offset(0, (layers[0].y >> 12) + SCREENS_DISTANCE);
    setSubBG2Offset(0, (layers[1].y >> 12) + SCREENS_DISTANCE);
    setSubBG3Offset(0, (layers[2].y >> 12) + SCREENS_DISTANCE);
}

void BalloonRacing::scroll()
{
    if (stopsScrolling)
        return;
    for (s32 i = 0; i < LAYER_COUNT; i++) {
        Layer& layer = layers[i];
        s32 y = yoshis[0].y >> 12;
        if (y >= 928)
            layer.y = START_SCROLL;
        else if (y <= 320)
            layer.y = 0;
        else
            layer.y = yoshis[0].y - FX32(320);
        if (layer.y >> ROW_SHIFT != layer.drawnY >> ROW_SHIFT) {
            loadRows(i);
            layer.drawnY = layer.y;
        }
    }
    setScroll();
}

// A row of a layer's map into the one that the hardware shows, which has room for 64.
static inline void loadRow(u32 mapOffset, s32 row, u16* map)
{
    u16* to = map + (((row & 0x20) << 5) + ((row & 0x1F) << 5));
    for (s32 i = 0; i < 32; i++)
        MIi_CpuClear16(((u16*)G2_GetBG3CharPtr())[row * 32 + i + mapOffset], to + i, 2);
}

void BalloonRacing::loadRows(s32 index)
{
    static const u16 mapOffsets[LAYER_COUNT] = { 0x7000, 0x5800, 0x4000 };      // in the maps' elements

    const Layer& layer = layers[index];
    s32 ahead = layer.y < layer.drawnY ? ROWS_BEHIND : ROWS_AHEAD;
    void* map;
    if (index == 0)
        map = G2_GetBG0ScrPtr();
    else if (index == 1)
        map = G2_GetBG2ScrPtr();
    else
        map = G2_GetBG3ScrPtr();
    loadRow(mapOffsets[index], ahead + (layer.y >> ROW_SHIFT), (u16*)map);

    if (index == 0)
        map = G2S_GetBG0ScrPtr();
    else if (index == 1)
        map = G2S_GetBG2ScrPtr();
    else
        map = G2S_GetBG3ScrPtr();
    loadRow(mapOffsets[index], ahead + ((layer.y + (SCREENS_DISTANCE << 12)) >> ROW_SHIFT), (u16*)map);
}

void BalloonRacing::loadStartMaps()
{
    loadGraphics(FILE_SKY_MAP + 2, G2_GetBG3ScrPtr);
    loadGraphics(FILE_CLOUD_MAP + 2, G2_GetBG2ScrPtr);
    loadGraphics(FILE_FRONT_MAP + 2, G2_GetBG0ScrPtr);
    loadGraphics(FILE_SKY_MAP + 2, G2S_GetBG3ScrPtr);
    loadGraphics(FILE_CLOUD_MAP + 2, G2S_GetBG2ScrPtr);
    loadGraphics(FILE_FRONT_MAP + 2, G2S_GetBG0ScrPtr);
}

void BalloonRacing::resetScrolling()
{
    for (s32 i = 0; i < LAYER_COUNT; i++) {
        layers[i].x = 0;
        layers[i].y = START_SCROLL;
        layers[i].drawnY = START_SCROLL;
    }
    setScroll();
}

// ---------------------------------------------------------------- the course of the game

bool BalloonRacing::isOver()
{
    if (fallTimer != 0) {
        fallTimer--;
        if (fallTimer == 0)
            return true;
    }
    if (inGoal != 0) {
        won++;
        return true;
    }
    if (!timer.active && timer.seconds == 0) {
        Sound::playGameSFX(Sound::SFX_VS_BAL_BURST_LAST);
        yoshis[0].state = Yoshi::FALLING;
        yoshis[0].animation = Yoshi::ANIMATION_FALL;
        yoshis[0].velocity = -FX32(1);
        stopsScrolling = true;
        return true;
    }
    return false;
}

void BalloonRacing::updateEnd()
{
    updateFlyGuys();
    updateYoshi();
    scroll();
    if (stateTimer == 0)
        return;
    stateTimer--;
    if (stateTimer != 0)
        return;
    clearTimer();
    if (won != 0) {
        removeBanners(Banner::BLOW);
        EndSequence::setNextBanner(Banner::GOAL);
        startEndSequence(EndSequence::CLEAR_ALL);
    } else {
        removeBanners(Banner::BLOW);
        startEndSequence(EndSequence::SHORT_GAME_OVER);
    }
    hidePauseHint();
}

void BalloonRacing::updateRace()
{
    if (isOver()) {
        state = END;
        stateTimer = 48;
        return;
    }
    updateTimer();
    updateBlowPrompt();
    updateFlyGuys();
    updateYoshi();
    scroll();
}

void BalloonRacing::updateCountdownState()
{
    updateCountdown();
    updateFlyGuys();
    updateYoshi();
    if (countdown.active)
        return;
    stateTimer++;
    if (stateTimer < 32)
        return;
    removeBanners(Banner::START);
    state = RACE;
    startBalloons();
    startTimer();
    startBlowPrompt();
}

void BalloonRacing::updateStart()
{
    showPauseHint();
    startCountdown();
    startArrow();
    state = COUNTDOWN;
}

void BalloonRacing::reset()
{
    clearYoshi();
    resetScrolling();
    clearCountdown();
    clearArrow();
    clearFlyGuys();
    clearTimer();
    clearWings();
    stopBlowPrompt();
    unk2B34 = 0;
    unk2B35 = 0;
    won = 0;
    inGoal = 0;
    stopsScrolling = false;
    fallTimer = 0;
}

BalloonRacing::BalloonRacing()
{
}

BalloonRacing::~BalloonRacing()
{
    Microphone::stop();
    if (BlowDetector::isOn())
        BlowDetector::turnOff();
    if (recording != NULL) {
        Memory::deallocate(recording);
        recording = NULL;
    }
    if (samples != NULL) {
        Memory::deallocate(samples);
        samples = NULL;
    }
}

void BalloonRacing::restart(s32)
{
    reset();
    loadStartMaps();
    startYoshi();
    startFlyGuys();
    startWings();
    state = START;
}

s32 BalloonRacing::onRender()
{
    drawCountdown();
    drawTimer();
    drawYoshi();
    drawFlyGuys();
    drawWings();
    return true;
}

s32 BalloonRacing::onUpdate()
{
    (this->*stateFunctions[state])();
    updateArrow();
    updateWings();
    return true;
}

s32 BalloonRacing::onCreate()
{
    visiblePlanes |= GX_PLANE_BG3;
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(2);
    G2_SetBG3Control(GX_BGCNT(2, GX_BGCNT_256_COLORS, 0x12, 5, 0));
    loadGraphics(FILE_SKY_TILES, G2_GetBG3CharPtr);
    loadGraphics(FILE_SKY_MAP + 2, G2_GetBG3ScrPtr);

    visiblePlanes |= GX_PLANE_BG2;
    G2_BG3Mosaic(false);                        // BG2 must have been meant
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(2);
    G2_SetBG2Control(GX_BGCNT(2, 0, 0x14, 3, 0));
    loadGraphics(FILE_CLOUD_TILES, G2_GetBG2CharPtr);
    loadPalette(FILE_CLOUD_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadGraphics(FILE_CLOUD_MAP + 2, G2_GetBG2ScrPtr);

    visiblePlanes |= GX_PLANE_BG0;
    G2_SetBG0Priority(1);
    G2_SetBG0Control(GX_BGCNT(2, 0, 0x16, 3, 0));
    loadGraphics(FILE_FRONT_MAP + 2, G2_GetBG0ScrPtr);

    void* spriteTiles = FS::loadExtFile(FILE_SPRITE_TILES);
    void* spritePalette = FS::loadExtFile(FILE_SPRITE_PALETTE);
    MI_UncompressLZ16(spriteTiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(spritePalette, 0, GAME_SPRITE_PALETTE_SIZE);

    // The same for the lower screen.
    visiblePlanesSub |= GX_PLANE_BG3;
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(2);
    G2S_SetBG3Control(GX_BGCNT(2, GX_BGCNT_256_COLORS, 0x12, 5, 0));
    loadGraphics(FILE_SKY_TILES, G2S_GetBG3CharPtr);
    loadGraphics(FILE_SKY_MAP + 2, G2S_GetBG3ScrPtr);

    visiblePlanesSub |= GX_PLANE_BG2;
    G2S_BG3Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(2);
    G2S_SetBG2Control(GX_BGCNT(2, 0, 0x14, 3, 0));
    loadGraphics(FILE_CLOUD_TILES, G2S_GetBG2CharPtr);
    loadPalette(FILE_CLOUD_PALETTE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadGraphics(FILE_CLOUD_MAP + 2, G2S_GetBG2ScrPtr);

    visiblePlanesSub |= GX_PLANE_BG0;
    G2S_SetBG0Priority(1);
    G2S_SetBG0Control(GX_BGCNT(2, 0, 0x16, 3, 0));
    loadGraphics(FILE_FRONT_MAP + 2, G2S_GetBG0ScrPtr);

    MI_UncompressLZ16(spriteTiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(spritePalette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(spriteTiles);
    FS::unloadFile(spritePalette);

    // All parts of the maps, for loadRows().
    loadGraphics(FILE_SKY_MAP, G2_GetBG3CharPtr, MAPS_OFFSET);
    loadGraphics(FILE_SKY_MAP + 1, G2_GetBG3CharPtr, MAPS_OFFSET + MAP_PART_SIZE);
    loadGraphics(FILE_SKY_MAP + 2, G2_GetBG3CharPtr, MAPS_OFFSET + 2 * MAP_PART_SIZE);
    loadGraphics(FILE_CLOUD_MAP, G2_GetBG3CharPtr, MAPS_OFFSET + 3 * MAP_PART_SIZE);
    loadGraphics(FILE_CLOUD_MAP + 1, G2_GetBG3CharPtr, MAPS_OFFSET + 4 * MAP_PART_SIZE);
    loadGraphics(FILE_CLOUD_MAP + 2, G2_GetBG3CharPtr, MAPS_OFFSET + 5 * MAP_PART_SIZE);
    loadGraphics(FILE_FRONT_MAP, G2_GetBG3CharPtr, MAPS_OFFSET + 6 * MAP_PART_SIZE);
    loadGraphics(FILE_FRONT_MAP + 1, G2_GetBG3CharPtr, MAPS_OFFSET + 7 * MAP_PART_SIZE);
    loadGraphics(FILE_FRONT_MAP + 2, G2_GetBG3CharPtr, MAPS_OFFSET + 8 * MAP_PART_SIZE);

    GX_SetBankForBGExtPltt(GX_VRAM_G);
    GX_BeginLoadBGExtPltt();
    void* palette = FS::loadExtFile(FILE_SKY_PALETTE);
    GX_LoadBGExtPltt(palette, 0x6000, 0x200);
    GX_EndLoadBGExtPltt();
    GX_SetBankForSubBGExtPltt(GX_VRAM_H);
    GXS_BeginLoadBGExtPltt();
    GXS_LoadBGExtPltt(palette, 0x6000, 0x200);
    GXS_EndLoadBGExtPltt();
    FS::unloadFile(palette);

    recording = Memory::allocate(MICROPHONE_BUFFER_SIZE, 32);
    samples = Memory::allocate(MICROPHONE_BUFFER_SIZE, 32);
    microphone.buffer = recording;
    microphone.bufferSize = MICROPHONE_BUFFER_SIZE;
    microphone.samples = samples;
    microphone.maxSamples = 1000;
    microphone.type = MIC_SAMPLING_TYPE_SIGNED_8BIT;
    microphone.frequency = 8000;
    microphone.measurements = Microphone::MEASURE_PEAK;
    Microphone::init();
    Microphone::setup(&microphone);
    Microphone::setGain(Microphone::MAX_GAIN);
    BlowDetector::setup();
    Microphone::start();
    BlowDetector::turnOn();
    BlowDetector::setStrictness(BlowDetector::NORMAL);

    setScreenGap(32);
    restart(EndSequence::NONE);
    return true;
}

Object* BalloonRacing::create()
{
    return new BalloonRacing;
}

}

// ov129
#include "Minigame/Games/VersusHideAndBooSeek.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"

namespace Minigame {

#define LAMP_RADIUS 64                      // pixels
#define WALL_BOO_STEPS 8
#define FLICKER_STEPS 8

VersusHideAndBooSeek::~VersusHideAndBooSeek()
{
}

// ---------------------------------------------------------------- the upper screen in the dark

void VersusHideAndBooSeek::drawWallBoo()
{
    if (wallBoo.visible)
        drawPictureOnUpper(wallBooPictures[wallBoo.frame], wallBoo.x >> 12, wallBoo.y >> 12, OWN_PALETTE, OWN_PRIORITY);
}

static const s32 wallBooFrames[WALL_BOO_STEPS] = { 0, 1, 2, 3, 4, 3, 2, 1 };

void VersusHideAndBooSeek::updateWallBoo()
{
    if (!wallBoo.active)
        return;
    wallBoo.frameTimer++;
    if (wallBoo.frameTimer < 6)
        return;
    wallBoo.frameTimer = 0;
    wallBoo.step++;
    if (wallBoo.step >= WALL_BOO_STEPS)
        wallBoo.step = 0;
    wallBoo.frame = wallBooFrames[wallBoo.step];
}

void VersusHideAndBooSeek::showWallBoo()
{
    wallBoo.active = true;
    wallBoo.visible = true;
    wallBoo.x = FX32(getSharedRandomBelow(9) * 16 + 64);
    wallBoo.y = FX32(getSharedRandomBelow(7) * 16 + 48);
}

void VersusHideAndBooSeek::hideWallBoo()
{
    wallBoo.active = false;
    wallBoo.visible = false;
    wallBoo.frameTimer = 0;
    wallBoo.step = 0;
    wallBoo.frame = 0;
}

void VersusHideAndBooSeek::turnLampOff()
{
    lamps[0].visible = false;
    lamps[0].active = false;
    hideWallBoo();
    GX_SetVisibleWnd(GX_WND_NONE);
}

void VersusHideAndBooSeek::updateLampOff(s32 index)
{
    lamps[index].visible = false;
    lamps[index].active = false;
    GX_SetVisibleWnd(GX_WND_NONE);
}

// Each time the light leaves the picture the Boo goes, and perhaps there is one in another place.
void VersusHideAndBooSeek::updateLampMove(s32 index)
{
    Lamp& lamp = lamps[index];
    lamp.x += FX_Mul(FX_Cos(lamp.angle), lamp.speed);
    lamp.y += FX_Mul(FX_Sin(lamp.angle), lamp.speed);
    s32 x = lamp.x >> 12;
    s32 y = lamp.y >> 12;
    u16 angle = lamp.angle;
    s32 turns = 0;
    if (x - LAMP_RADIUS > 256) {
        angle = 0x8000 - angle;
        lamp.x = FX32(256 + LAMP_RADIUS);
        turns++;
    } else if (x + LAMP_RADIUS < 0) {
        angle = 0x8000 - angle;
        lamp.x = -FX32(LAMP_RADIUS);
        turns++;
    }
    if (y - LAMP_RADIUS > 192) {
        angle = -angle;
        lamp.y = FX32(192 + LAMP_RADIUS);
        turns++;
    } else if (y + LAMP_RADIUS < 0) {
        angle = -angle;
        lamp.y = -FX32(LAMP_RADIUS);
        turns++;
    }
    lamp.angle = angle;
    if (turns == 0)
        return;
    hideWallBoo();
    if (getSharedRandomBelow(8) & 1)
        showWallBoo();
}

void VersusHideAndBooSeek::updateLampStart(s32 index)
{
    lamps[index].visible = true;
    lamps[index].state = LAMP_MOVE;
}

void VersusHideAndBooSeek::drawLamp()
{
    if (lamps[0].visible)
        drawPictureOnUpper(lampPicture, lamps[0].x >> 12, lamps[0].y >> 12, OWN_PALETTE, OWN_PRIORITY);
}

void VersusHideAndBooSeek::updateLamp()
{
    if (lamps[0].active)
        (this->*lampFunctions[lamps[0].state])(0);
}

// It comes in from any side, but not straight. Outside of its light there is only the black background and the sprites.
void VersusHideAndBooSeek::startLamp()
{
    Lamp& lamp = lamps[0];
    lamp.active = true;
    lamp.visible = false;
    lamp.state = LAMP_START;
    lamp.unk13 = 0;
    if (getSharedRandomBelow(8) & 1) {
        lamp.x = FX32(getSharedRandomBelow(16) * 16);
        if (getSharedRandomBelow(8) & 1) {
            lamp.y = -FX32(LAMP_RADIUS);
            lamp.angle = (getSharedRandomBelow(7) + 1) << 12;
        } else {
            lamp.y = FX32(192 + LAMP_RADIUS);
            lamp.angle = (getSharedRandomBelow(7) + 9) << 12;
        }
    } else {
        lamp.y = FX32(getSharedRandomBelow(12) * 16);
        if (getSharedRandomBelow(8) & 1) {
            lamp.x = -FX32(LAMP_RADIUS);
            lamp.angle = (getSharedRandomBelow(7) + 13) << 12;
        } else {
            lamp.x = FX32(256 + LAMP_RADIUS);
            lamp.angle = (getSharedRandomBelow(7) + 3) << 12;
        }
    }
    if ((lamp.angle & 0x3FFF) == 0) {
        if (getSharedRandomBelow(8) & 1)
            lamp.angle += (getSharedRandomBelow(2) + 1) << 12;
        else
            lamp.angle -= (getSharedRandomBelow(2) + 1) << 12;
    }
    lamp.speed = FX32(4);
    lamp.unkE = 16;
    G2_SetWndOBJInsidePlane(GX_PLANE_BG3 | GX_PLANE_OBJ, true);
    G2_SetWndOutsidePlane(GX_PLANE_BG2 | GX_PLANE_OBJ, false);
    GX_SetVisibleWnd(GX_WND_OBJ);
    visibleWindows = GX_WND_OBJ;
}

void VersusHideAndBooSeek::hideLamp()
{
    lamps[0].active = false;
    lamps[0].visible = false;
    lamps[0].state = LAMP_START;
}

// ---------------------------------------------------------------- the time

void VersusHideAndBooSeek::stopTime()
{
    timeRuns = false;
    timeVisible = false;
}

void VersusHideAndBooSeek::startTime()
{
    timeRuns = true;
    timeVisible = true;
}

void VersusHideAndBooSeek::drawTheTime()
{
    if (!timeVisible)
        return;
    drawLargeNumber(128, 96, seconds, ON_UPPER, 0, FX32(0.5), 0, YELLOW_DIGITS);
    drawSpriteOnUpper(pictures[TIME], 128, 72, NULL);
}

void VersusHideAndBooSeek::updateTime()
{
    if (!timeRuns)
        return;
    secondFrames++;
    if (secondFrames < 60)
        return;
    secondFrames = 0;
    seconds--;
    if (seconds == 0) {
        timeRuns = false;
        Sound::playGameSFX(Sound::SFX_VS_TIMEUP_B);
        return;
    }
    if ((s16)seconds >= 11)
        return;
    if ((s16)seconds >= 7)
        Sound::playGameSFX(Sound::SFX_VS_COUNT_B2);
    else if ((s16)seconds >= 4)
        Sound::playGameSFX(Sound::SFX_VS_COUNT_B1);
    else
        Sound::playGameSFX(Sound::SFX_VS_COUNT_B0);
}

void VersusHideAndBooSeek::setupTime()
{
    timeRuns = false;
    if (Net::connectedConsoleCount == 2)
        seconds = 20;
    else if (Net::connectedConsoleCount == 3)
        seconds = 15;
    else
        seconds = 10;
    secondFrames = 0;
}

// ---------------------------------------------------------------- the light and the large Boo

static const u16 versusFlickerTimes[FLICKER_STEPS] = { 24, 24, 8, 8, 4, 4, 4, 4 };

void VersusHideAndBooSeek::updateFlicker()
{
    if (flickerStep >= FLICKER_STEPS)
        return;
    flickerTimer++;
    if (flickerTimer >= versusFlickerTimes[flickerStep]) {
        flickerStep++;
        flickerTimer = 0;
        if (flickerStep & 1)
            setLight(true);
        else
            setLight(false);
    }
    if (flickerStep >= FLICKER_STEPS)
        setLight(true);
}

void VersusHideAndBooSeek::drawRope()
{
    if (rope.visible)
        drawPictureOnUpper(ropePicture, rope.x >> 12, rope.y >> 12, OWN_PALETTE, OWN_PRIORITY);
}

void VersusHideAndBooSeek::updateRope()
{
}

void VersusHideAndBooSeek::showRope()
{
    rope.x = FX32(80);
    rope.y = FX32(64);
    rope.active = true;
    rope.visible = true;
}

void VersusHideAndBooSeek::hideRope()
{
    rope.active = false;
    rope.visible = false;
}

void VersusHideAndBooSeek::drawLargeBoo()
{
    const LargeBoo& boo = largeBoos[0];
    if (boo.visible)
        drawPicture(TOP_SCREEN, largeBooPictures[boo.frame], boo.x >> 12, boo.y >> 12, OWN_PALETTE, 0, FX32(1), FX32(1),
                    boo.rotation, OWN_MODE);
}

void VersusHideAndBooSeek::updateLargeBooGo(s32 index)
{
    if (largeBoos[index].timer != 0) {
        largeBoos[index].timer--;
        if (largeBoos[index].timer == 0)
            visiblePlanes |= GX_PLANE_BG2;          // black
        return;
    }
    largeBoos[index].visible = false;
    largeBoos[index].active = false;
    hideRope();
    visiblePlanesSub |= GX_PLANE_BG0;
    Sound::playGameSFX(Sound::SFX_MGS_TOFF);
    phase = SEARCH;
    hideBoos();
    showBanner(Banner::START, 128, 96, ON_UPPER, OWN_PRIORITY, Banner::USUAL_MOTION);
    Sound::playGameSFX(Sound::SFX_MGS_TKIERU);
    cursors.enable(ALL_PLAYERS);
    setLight(false);
    startLamp();
}

void VersusHideAndBooSeek::updateLargeBooPull(s32 index)
{
    LargeBoo& boo = largeBoos[index];
    if (boo.pullsUp == 0) {
        boo.timer++;
        boo.y += boo.speedY;
        rope.y += boo.speedY;
        if (boo.speedY >= FX32(0.5))
            boo.speedY -= 0x20;
        if (boo.timer < 16)
            return;
        boo.timer = 0;
        boo.pullsUp++;
        boo.speedY = 0;
    } else if (boo.pullsUp == 1) {
        boo.timer++;
        if (boo.timer == 16)
            boo.speedY = -FX32(1);
        boo.y += boo.speedY;
        rope.y += boo.speedY;
        if (boo.speedY <= -FX32(0.5))
            boo.speedY += 0x20;
        if (boo.timer < 32)
            return;
        boo.timer = 32;
        boo.pullsUp = 0;
        boo.state = LARGE_BOO_GO;
    }
}

static const u8 versusLargeBooLookFrames[8] = { 0, 1, 2, 3, 4, 3, 2, 1 };
static const u8 versusLargeBooComeInFrames[8] = { 0, 1, 2, 3, 4, 3, 2, 1 };

void VersusHideAndBooSeek::updateLargeBooLook(s32 index)
{
    LargeBoo& boo = largeBoos[index];
    boo.frameTimer++;
    if (boo.frameTimer < 8)
        return;
    boo.frameTimer = 0;
    boo.step++;
    if (boo.step < 8) {
        boo.frame = versusLargeBooLookFrames[boo.step];
        return;
    }
    boo.step = 0;
    boo.frame = 0;
    boo.state = LARGE_BOO_PULL;
    boo.timer = 0;
    boo.speedY = FX32(1);
    Sound::playGameSFX(Sound::SFX_MGS_TURNOFF);
}

void VersusHideAndBooSeek::updateLargeBooComeIn(s32 index)
{
    LargeBoo& boo = largeBoos[index];
    boo.frameTimer++;
    if (boo.frameTimer >= 8) {
        boo.frameTimer = 0;
        boo.step++;
        if (boo.step >= 8)
            boo.step = 0;
        boo.frame = versusLargeBooComeInFrames[boo.step];
    }
    if (boo.x >> 12 <= 128) {
        boo.x = FX32(128);
    } else {
        boo.x += boo.speedX;
        if (boo.speedX <= -FX32(0.375))
            boo.speedX += 0x20;
    }
    if (boo.timer != 0) {
        boo.timer--;
        return;
    }
    Sound::playGameSFX(Sound::SFX_MGS_TTRICK);
    boo.state = LARGE_BOO_LOOK;
    boo.step = 0;
    boo.frame = 0;
    boo.frameTimer = 0;
    boo.speedX = 0;
}

void VersusHideAndBooSeek::updateLargeBooStart(s32 index)
{
    largeBoos[index].state = LARGE_BOO_COME_IN;
    largeBoos[index].timer = 64;
    largeBoos[index].speedX = -0xB00;
}

void VersusHideAndBooSeek::updateLargeBoo()
{
    if (largeBoos[0].active)
        (this->*largeBooFunctions[largeBoos[0].state])(0);
}

void VersusHideAndBooSeek::startLargeBoo()
{
    largeBoos[0].x = FX32(160);
    largeBoos[0].y = FX32(96);
    largeBoos[0].active = true;
    largeBoos[0].visible = true;
    largeBoos[0].state = LARGE_BOO_START;
    largeBoos[0].frame = 0;
    largeBoos[0].rotation = 0;
    largeBoos[0].frameTimer = 0;
    largeBoos[0].timer = 0;
    largeBoos[0].unk1B = 0;
    largeBoos[0].step = 0;
    largeBoos[0].pullsUp = 0;
}

void VersusHideAndBooSeek::hideLargeBoo()
{
    largeBoos[0].visible = false;
    largeBoos[0].active = false;
}

}

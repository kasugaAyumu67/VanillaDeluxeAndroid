// ov128
#include "Minigame/Games/HideAndBooSeek.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "System/FS.hpp"

namespace Minigame {

#define FILE_BOO_RESULT_TILES 0xD909

#define LUIGI_Y 192
#define LUIGI_STAND_PICTURE 8
#define LUIGI_FACES_RIGHT 4                 // added to the frame

// ---------------------------------------------------------------- Luigi

static const u8 luigiDirections[2] = { HideAndBooSeek::LUIGI_WALK_LEFT, HideAndBooSeek::LUIGI_WALK_RIGHT };
static const u16 luigiStandTimes[2] = { 8, 12 };

// Two pictures of the wall, one below the other.
inline void HideAndBooSeek::setLight(bool on)
{
    if (on)
        setBG3Offset(0, 0);
    else
        setBG3Offset(0, 256);
}

void HideAndBooSeek::showResultLuigi()
{
    if (won)
        luigis[0].frame = 3;
    else
        luigis[0].frame = 4;
    luigis[0].x = FX32(128);
    luigis[0].y = FX32(256);
    luigis[0].speedY = -FX32(1.5);
    luigis[0].frameTimer = 0;
    luigis[0].facesRight = false;
    luigis[0].state = LUIGI_RESULT;
    luigis[0].visible = true;
    timeVisible = false;
}

void HideAndBooSeek::sendLuigiAway()
{
    if (luigis[0].active)
        luigis[0].leaving = true;
}

void HideAndBooSeek::drawLuigi()
{
    const Luigi& luigi = luigis[0];
    if (!luigi.visible)
        return;
    s32 picture = luigi.frame;
    if (luigi.facesRight)
        picture += LUIGI_FACES_RIGHT;
    drawPictureOnUpper(luigi.state == LUIGI_RESULT ? luigiResultPictures[picture] : luigiWalkingPictures[picture],
                       luigi.x >> 12, luigi.y >> 12, OWN_PALETTE, OWN_PRIORITY);
}

void HideAndBooSeek::updateLuigiResult(s32 index)
{
    Luigi& luigi = luigis[index];
    if (luigi.y >> 12 == LUIGI_Y) {
        luigi.frameTimer++;
        if (won) {
            if (luigi.frame < 3 && luigi.frameTimer >= 4) {
                luigi.frameTimer = 0;
                luigi.frame++;
            }
        } else if (luigi.frame < 6 && luigi.frameTimer >= 8) {
            luigi.frameTimer = 0;
            luigi.frame++;
        }
        return;
    }
    luigi.visible = true;
    luigi.y += luigi.speedY;
    luigi.speedY -= FX32(0.125);
    if (luigi.y >> 12 > LUIGI_Y)
        return;
    luigi.y = FX32(LUIGI_Y);
    luigi.speedY = 0;
    luigi.frameTimer = 0;
    if (won)
        luigi.frame = 0;
}

void HideAndBooSeek::updateLuigiGone(s32 index)
{
}

void HideAndBooSeek::updateLuigiChangeClothes(s32 index)
{
    luigis[index].speedX = 0;
    luigis[index].speedY = 0;
    luigis[index].visible = false;
    void* tiles = FS::loadExtFile(FILE_BOO_RESULT_TILES);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    luigis[index].state = LUIGI_GONE;
    FS::unloadFile(tiles);
}

void HideAndBooSeek::updateLuigiLeave(s32 index)
{
    Luigi& luigi = luigis[index];
    luigi.frameTimer++;
    if (luigi.frameTimer >= 8) {
        luigi.frameTimer = 0;
        luigi.frame++;
        if (luigi.frame >= 4)
            luigi.frame = 0;
    }
    luigi.x += luigi.speedX;
    s32 x = luigi.x >> 12;
    if (luigi.facesRight) {
        if (x >= 288)
            luigi.state = LUIGI_CHANGE_CLOTHES;
        else if (luigi.speedX <= FX32(3))
            luigi.speedX += FX32(0.125);
    } else {
        if (x <= -32)
            luigi.state = LUIGI_CHANGE_CLOTHES;
        else if (luigi.speedX >= -FX32(3))
            luigi.speedX -= FX32(0.125);
    }
}

void HideAndBooSeek::updateLuigiTurn(s32 index)
{
    Luigi& luigi = luigis[index];
    if (luigi.leaving) {
        luigi.state = LUIGI_CHANGE_CLOTHES;
        return;
    }
    if (luigi.timer != 0) {
        luigi.timer--;
        return;
    }
    luigi.visible = true;
    if (luigi.x >> 12 < 0) {
        luigi.facesRight = true;
        luigi.x = -FX32(128);
        luigi.speedX = FX32(4.5);
        luigi.state = LUIGI_WALK_RIGHT;
    } else {
        luigi.facesRight = false;
        luigi.x = FX32(384);
        luigi.speedX = -FX32(4.5);
        luigi.state = LUIGI_WALK_LEFT;
    }
}

void HideAndBooSeek::updateLuigiWalkRight(s32 index)
{
    Luigi& luigi = luigis[index];
    luigi.frameTimer++;
    if (luigi.frameTimer >= 4) {
        luigi.frameTimer = 0;
        luigi.frame++;
        if (luigi.frame >= 4)
            luigi.frame = 0;
    }
    luigi.x += luigi.speedX;
    s32 x = luigi.x >> 12;
    if (x >= 192) {
        if (luigi.speedX >= FX32(0.5))
            luigi.speedX -= 0x80;
    } else {
        if (luigi.speedX <= FX32(7))
            luigi.speedX += FX32(0.25);
    }
    if (x < 288)
        return;
    luigi.speedX = 0;
    luigi.x = FX32(288);
    luigi.state = LUIGI_TURN;
    luigi.timer = 8;
    luigi.visible = false;
    if (luigi.leaving)
        luigi.state = LUIGI_CHANGE_CLOTHES;
}

void HideAndBooSeek::updateLuigiWalkLeft(s32 index)
{
    Luigi& luigi = luigis[index];
    luigi.frameTimer++;
    if (luigi.frameTimer >= 4) {
        luigi.frameTimer = 0;
        luigi.frame++;
        if (luigi.frame >= 4)
            luigi.frame = 0;
    }
    luigi.x += luigi.speedX;
    s32 x = luigi.x >> 12;
    if (x <= 64) {
        if (luigi.speedX <= -FX32(0.5))
            luigi.speedX += 0x80;
    } else {
        if (luigi.speedX >= -FX32(7))
            luigi.speedX -= FX32(0.25);
    }
    if (x > -32)
        return;
    luigi.x = -FX32(32);
    luigi.speedX = 0;
    luigi.state = LUIGI_TURN;
    luigi.timer = 8;
    luigi.visible = false;
    if (luigi.leaving)
        luigi.state = LUIGI_CHANGE_CLOTHES;
}

void HideAndBooSeek::updateLuigiStand(s32 index)
{
    Luigi& luigi = luigis[index];
    u8 step = luigi.frame - LUIGI_STAND_PICTURE;
    if (step < 2) {
        luigi.frameTimer++;
        if (luigi.frameTimer >= luigiStandTimes[step]) {
            luigi.frameTimer = 0;
            luigi.frame++;
        }
    }
    if (luigi.timer != 0) {
        luigi.timer--;
        return;
    }
    visiblePlanes &= ~GX_PLANE_BG2;
    setLight(false);
    luigi.state = luigiDirections[getRandomBelow(2)];
    luigi.frameTimer = 0;
    luigi.frame = 0;
    if (luigi.state == LUIGI_WALK_LEFT) {
        luigi.facesRight = false;
        luigi.speedX = -FX32(4.5);
        luigi.x = FX32(384);
    } else {
        luigi.facesRight = true;
        luigi.speedX = FX32(4.5);
        luigi.x = -FX32(128);
    }
    if (luigi.leaving)
        luigi.state = LUIGI_LEAVE;
}

void HideAndBooSeek::updateLuigiComeUp(s32 index)
{
    Luigi& luigi = luigis[index];
    luigi.visible = true;
    luigi.y += luigi.speedY;
    luigi.speedY -= 0x100;
    if (luigi.y >> 12 > LUIGI_Y)
        return;
    luigi.y = FX32(LUIGI_Y);
    luigi.speedY = 0;
    luigi.state = LUIGI_STAND;
    luigi.timer = 48;
    showBanner(Banner::START, 128, 64, ON_UPPER, OWN_PRIORITY, Banner::USUAL_MOTION);
}

void HideAndBooSeek::updateLuigi()
{
    if (luigis[0].active)
        (this->*luigiFunctions[luigis[0].state])(0);
}

void HideAndBooSeek::startLuigi()
{
    luigis[0].active = true;
    luigis[0].x = FX32(128);
    luigis[0].y = FX32(256);
    luigis[0].speedX = 0;
    luigis[0].speedY = -FX32(1.5);
    luigis[0].frameTimer = 0;
    luigis[0].timer = 0;
    luigis[0].state = LUIGI_COME_UP;
    luigis[0].frame = LUIGI_STAND_PICTURE;
    luigis[0].facesRight = false;
    luigis[0].leaving = false;
    G2_SetBlendAlpha(GX_PLANE_NONE, GX_PLANE_BG2 | GX_PLANE_BG3, 12, 16);       // the flashlight's
}

void HideAndBooSeek::hideLuigi()
{
    luigis[0].active = false;
    luigis[0].visible = false;
}

// ---------------------------------------------------------------- the light and the large Boo

static const u16 flickerTimes[8] = { 24, 24, 8, 8, 4, 4, 4, 4 };

void HideAndBooSeek::updateFlicker()
{
    if (flickerStep >= 8)
        return;
    flickerTimer++;
    if (flickerTimer >= flickerTimes[flickerStep]) {
        flickerStep++;
        flickerTimer = 0;
        setLight(flickerStep & 1);
    }
    if (flickerStep >= 8)
        setLight(true);
}

void HideAndBooSeek::drawRope()
{
    if (rope.visible)
        drawPictureOnUpper(ropePicture, rope.x >> 12, rope.y >> 12, OWN_PALETTE, OWN_PRIORITY);
}

void HideAndBooSeek::updateRope()
{
}

void HideAndBooSeek::showRope()
{
    rope.x = FX32(80);
    rope.y = FX32(64);
    rope.active = true;
    rope.visible = true;
}

void HideAndBooSeek::hideRope()
{
    rope.active = false;
    rope.visible = false;
}

void HideAndBooSeek::drawLargeBoo()
{
    const LargeBoo& boo = largeBoos[0];
    if (boo.visible)
        drawPicture(TOP_SCREEN, largeBooPictures[boo.frame], boo.x >> 12, boo.y >> 12, OWN_PALETTE, 0, FX32(1), FX32(1),
                    boo.rotation, OWN_MODE);
}

void HideAndBooSeek::updateLargeBooGo(s32 index)
{
    if (largeBoos[index].timer != 0) {
        largeBoos[index].timer--;
        return;
    }
    largeBoos[index].visible = false;
    largeBoos[index].active = false;
    hideRope();
    visiblePlanes |= GX_PLANE_BG2;          // black
    visiblePlanesSub |= GX_PLANE_BG0;
    Sound::playGameSFX(Sound::SFX_MGS_TOFF);
    phase = SEARCH;
    hideBoos();
    startLuigi();
    Sound::playGameSFX(Sound::SFX_MGS_TKIERU);
}

void HideAndBooSeek::updateLargeBooPull(s32 index)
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

static const u8 largeBooLookFrames[8] = { 0, 1, 2, 3, 4, 3, 2, 1 };
static const u8 largeBooComeInFrames[8] = { 0, 1, 2, 3, 4, 3, 2, 1 };

void HideAndBooSeek::updateLargeBooLook(s32 index)
{
    LargeBoo& boo = largeBoos[index];
    boo.frameTimer++;
    if (boo.frameTimer < 8)
        return;
    boo.frameTimer = 0;
    boo.step++;
    if (boo.step < 8) {
        boo.frame = largeBooLookFrames[boo.step];
        return;
    }
    boo.step = 0;
    boo.frame = 0;
    boo.state = LARGE_BOO_PULL;
    boo.timer = 0;
    boo.speedY = FX32(1);
    Sound::playGameSFX(Sound::SFX_MGS_TURNOFF);
}

void HideAndBooSeek::updateLargeBooComeIn(s32 index)
{
    LargeBoo& boo = largeBoos[index];
    boo.frameTimer++;
    if (boo.frameTimer >= 8) {
        boo.frameTimer = 0;
        boo.step++;
        if (boo.step >= 8)
            boo.step = 0;
        boo.frame = largeBooComeInFrames[boo.step];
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

void HideAndBooSeek::updateLargeBooStart(s32 index)
{
    largeBoos[index].state = LARGE_BOO_COME_IN;
    largeBoos[index].timer = 64;
    largeBoos[index].speedX = -0xB00;
}

void HideAndBooSeek::updateLargeBoo()
{
    if (largeBoos[0].active)
        (this->*largeBooFunctions[largeBoos[0].state])(0);
}

void HideAndBooSeek::startLargeBoo()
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

void HideAndBooSeek::hideLargeBoo()
{
    largeBoos[0].visible = false;
    largeBoos[0].active = false;
}

}

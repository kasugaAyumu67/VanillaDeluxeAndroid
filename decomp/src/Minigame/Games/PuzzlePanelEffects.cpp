// ov128
#include "Minigame/Games/PuzzlePanel.hpp"
#include "Graphics/SpriteList.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "System/App.hpp"

namespace Minigame {

#define SCREEN_BOTTOM 192
#define SHAKE_FRAMES 60
#define SURPRISE_FRAMES 32

static GXOamAttr panelDust0[] = {
    SPRITE(5, -11, SPRITE_8X8, 121, 2),
    SPRITE(-12, -12, SPRITE_16X16, 25, 2),
    SPRITE(4, -12, SPRITE_8X16, 27, 2),
    SPRITE(-12, 4, SPRITE_16X8, 89, 2),
    SPRITE(4, 4, SPRITE_8X8, 91, 2),
    SPRITE(-19, -17, SPRITE_16X16, 122, 2),
    SPRITE(-18, 3, SPRITE_16X16, 186, 2),
    LAST_SPRITE(2, 1, SPRITE_16X16, 186, 2)
};

static GXOamAttr panelDust1[] = {
    SPRITE(-19, -18, SPRITE_16X16, 186, 2),
    SPRITE(-16, 3, SPRITE_8X8, 121, 2),
    SPRITE(9, 1, SPRITE_8X8, 153, 2),
    SPRITE(-8, -8, SPRITE_16X16, 122, 2),
    LAST_SPRITE(5, -18, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 186, 2)
};

static GXOamAttr panelDust2[] = {
    SPRITE(9, -17, SPRITE_8X8, 185, 2),
    SPRITE(-19, -4, SPRITE_8X8, 185, 2),
    SPRITE(-12, -15, SPRITE_8X8, 121, 2),
    SPRITE(8, -1, SPRITE_8X8, 185, 2),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 186, 2)
};

static GXOamAttr panelDust3[] = {
    SPRITE(-16, -18, SPRITE_8X8, 185, 2),
    LAST_SPRITE(-4, -4, SPRITE_8X8, 121, 2)
};

static GXOamAttr panelDust4[] = {
    SPRITE(-15, -14, SPRITE_16X16, 186, 2),
    SPRITE(-11, -13, SPRITE_16X16, 25, 2),
    SPRITE(5, -13, SPRITE_8X16, 27, 2),
    SPRITE(-11, 3, SPRITE_16X8, 89, 2),
    LAST_SPRITE(5, 3, SPRITE_8X8, 91, 2)
};

static GXOamAttr panelDust5[] = {
    SPRITE(5, -11, SPRITE_8X8, 121, 2),
    SPRITE(-8, -8, SPRITE_16X16, 122, 2),
    LAST_SPRITE(-11, -11, SPRITE_8X8, 153, 2)
};

static GXOamAttr* panelDustPictures[6] = {
    panelDust0, panelDust1, panelDust2, panelDust3, panelDust4, panelDust5
};

static GXOamAttr hearts0[] = {
    LAST_SPRITE(-16, -32, SPRITE_32X64 | SPRITE_FLIP_H, 28, 0)
};

static GXOamAttr hearts1[] = {
    SPRITE(-7, -31, SPRITE_16X16, 22, 0),
    LAST_SPRITE(-16, -32, SPRITE_32X64 | SPRITE_FLIP_H, 28, 0)
};

static GXOamAttr hearts2[] = {
    SPRITE(-7, -16, SPRITE_16X16, 22, 0),
    SPRITE(-7, -31, SPRITE_16X16, 22, 0),
    LAST_SPRITE(-16, -32, SPRITE_32X64 | SPRITE_FLIP_H, 28, 0)
};

static GXOamAttr hearts3[] = {
    SPRITE(-7, -1, SPRITE_16X16, 22, 0),
    SPRITE(-7, -16, SPRITE_16X16, 22, 0),
    SPRITE(-7, -31, SPRITE_16X16, 22, 0),
    LAST_SPRITE(-16, -32, SPRITE_32X64 | SPRITE_FLIP_H, 28, 0)
};

// The sphinx thinks of the hearts that are left.
static GXOamAttr* heartsPictures[4] = {
    hearts0, hearts1, hearts2, hearts3
};

static GXOamAttr pointerSprites[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 136, 0)
};

static GXOamAttr* pointerPicture = pointerSprites;

static const s32 surpriseHops[] = { 2, -2, 2, -2, 2 };
static const s32 surpriseSmallHops[] = { 1, -1, 1, -1, 1 };

// ---------------------------------------------------------------- the sphinxes

void PuzzlePanel::drawDust()
{
    for (s32 i = 0; i < MAX_PANEL_DUST; i++) {
        if (dust[i].visible)
            drawPictureOnBoth(panelDustPictures[dust[i].picture], dust[i].x >> 12, dust[i].y >> 12,
                              OWN_PALETTE, OWN_PRIORITY);
    }
}

void PuzzlePanel::updateDust()
{
    for (s32 i = 0; i < MAX_PANEL_DUST; i++) {
        Dust& cloud = dust[i];
        if (!cloud.active)
            continue;
        if (!cloud.still) {
            cloud.x += cloud.speedX;
            cloud.y += cloud.speedY;
            cloud.speedY -= 0x300;
            if (cloud.speedX > 0)
                cloud.speedX += 0xC00;
            else
                cloud.speedX -= 0xC00;
        }
        cloud.timer++;
        if (cloud.timer >= 4) {
            cloud.frame++;
            if (cloud.frame >= 5) {
                cloud.active = false;
                cloud.visible = false;
            }
        }
    }
}

void PuzzlePanel::addDust(fx32 x, fx32 y, s32 still)
{
    for (s32 i = 0; i < MAX_PANEL_DUST; i++) {
        Dust& cloud = dust[i];
        if (cloud.active)
            continue;
        cloud.active = true;
        cloud.visible = true;
        cloud.timer = 0;
        cloud.picture = 0;
        cloud.frame = 0;
        cloud.still = still;
        cloud.speedX = 0;
        cloud.speedY = 0;
        cloud.x = x;
        cloud.y = y;
        if (still)
            cloud.unk16 = 0;
        else
            cloud.unk16 = getRandomBelow(2);
        if (x >= FX32(128))                 // away from the edge of the screen
            cloud.speedX = -0x100;
        else
            cloud.speedX = 0x100;
        return;
    }
}

void PuzzlePanel::clearDust()
{
    for (s32 i = 0; i < MAX_PANEL_DUST; i++) {
        dust[i].active = false;
        dust[i].visible = false;
    }
}

// They shake for a second, then they fly up through both screens.
void PuzzlePanel::updateSphinxes()
{
    if (!sphinxesFlying) {
        sphinxTimer++;
        sphinxX = (sphinxTimer >> 1 & 1) ? FX32(2) : -FX32(2);
        if (dustDelay != 0) {
            dustDelay--;
        } else {
            s32 x = getRandomBelow(7) * 5;
            s32 y = getRandomBelow(16) + 176;
            addDust(FX32(x), FX32(y), false);
            x = 256 - getRandomBelow(7) * 5;
            y = getRandomBelow(16) + 176;
            addDust(FX32(x), FX32(y), false);
            dustDelay = 3;
        }
        if (sphinxTimer >= SHAKE_FRAMES) {
            sphinxesFlying++;
            sphinxTimer = 0;
            dustDelay = 0;
            sphinxX = 0;
            sphinxSpeed = FX32(1);
        }
    } else if (sphinxY < FX32(512)) {
        sphinxY += sphinxSpeed;
        sphinxSpeed += FX32(0.125);
        if (sphinxY >= FX32(512))
            sphinxY = FX32(512);
        if (dustDelay != 0) {
            dustDelay--;
        } else {
            // Below them. Between the screens the number stays one of pixels.
            s32 y = sphinxY >> 12;
            if (y >= 0 && y <= SCREEN_BOTTOM)
                y = FX32(SCREEN_BOTTOM - y);
            else if (y >= 256)
                y = FX32(-32 - (y - 256));
            addDust(getRandomBelow(7) * FX32(5), y, true);
            addDust(FX32(256 - getRandomBelow(7) * 5), y, true);
            dustDelay = 2;
        }
    }
    s32 x = sphinxX >> 12;
    s32 y = sphinxY >> 12;
    setBG2Offset(x, y);
    if (y >= 256)
        y = 256;
    setSubBG2Offset(x, y);
}

void PuzzlePanel::startSphinxes()
{
    sphinxesActive = true;
    sphinxX = 0;
    sphinxY = 0;
    unk255C = 0;
    sphinxSpeed = 0;
    sphinxTimer = 0;
    dustDelay = 0;
    sphinxesFlying = false;
    Sound::playGameSFX(Sound::SFX_MGS_PNLYOSI2);
}

void PuzzlePanel::resetSphinxes()
{
    sphinxesActive = false;
    setBG2Offset(0, 0);
    setSubBG2Offset(0, 0);
}

void PuzzlePanel::startSurprise()
{
    if (surprises[0].state != SURPRISE_NONE)
        return;
    surprises[0].state = SURPRISE_HOP;
    surprises[0].timer = 0;
    visiblePlanesSub |= GX_PLANE_BG0;
}

void PuzzlePanel::updateSurpriseHopAgain(s32 index)
{
    surprises[index].timer++;
    if (surprises[index].timer >= SURPRISE_FRAMES) {
        surprises[index].timer = 0;
        surprises[index].state = SURPRISE_NONE;
        setSubBG0Offset(0, 0);
        visiblePlanesSub &= ~GX_PLANE_BG0;
        Sound::playSFX(Sound::SFX_MGM_HERU_HEART);
        hearts--;
        return;
    }
    surprises[index].y = surpriseSmallHops[surprises[index].timer >> 3];
    if (surprises[index].timer == 1 || surprises[index].timer == 17)
        Sound::playGameSFX(Sound::SFX_MGS_PNLYOSI);
    setSubBG0Offset(0, surprises[index].y);
}

void PuzzlePanel::updateSurpriseHop(s32 index)
{
    surprises[index].timer++;
    if (surprises[index].timer >= SURPRISE_FRAMES) {
        surprises[index].timer = 0;
        surprises[index].state = SURPRISE_HOP_AGAIN;
        return;
    }
    surprises[index].y = surpriseHops[surprises[index].timer >> 3];
    if (surprises[index].timer == 1 || surprises[index].timer == 17)
        Sound::playGameSFX(Sound::SFX_MGS_PNLYOSI);
    setSubBG0Offset(0, surprises[index].y);
}

void PuzzlePanel::updateNoSurprise(s32 index)
{
}

void PuzzlePanel::updateSurprise()
{
    if (surprises[0].active)
        (this->*surpriseFunctions[surprises[0].state])(0);
}

void PuzzlePanel::showSurprise()
{
    surprises[0].active = true;
    surprises[0].unk0 = 0;
    surprises[0].y = 0;
    surprises[0].timer = 0;
    surprises[0].state = SURPRISE_NONE;
}

void PuzzlePanel::hideSurprise()
{
    surprises[0].active = false;
}

// ---------------------------------------------------------------- the pointer of the solution

void PuzzlePanel::drawPointer()
{
    if (pointerVisible)
        drawSpriteOnLower(pointerPicture, pointerX >> 12, pointerY >> 12, NULL);
}

void PuzzlePanel::updatePointerStill()
{
}

void PuzzlePanel::updatePointerDown()
{
    pointerStepTimer++;
    if (pointerStepTimer < 8)
        return;
    pointerStepTimer = 0;
    pointerY += FX32(4);
    pointerState = 2;
}

void PuzzlePanel::updatePointerUp()
{
    pointerStepTimer++;
    if (pointerStepTimer < 4)
        return;
    pointerStepTimer = 0;
    pointerY -= FX32(4);
    pointerState = 1;
}

void PuzzlePanel::updatePointer()
{
    if (!pointerActive)
        return;
    pointerTimer--;
    if (pointerTimer <= 0) {
        pointerTimer = 0;
        pointerActive = false;
        pointerVisible = false;
        return;
    }
    (this->*pointerFunctions[pointerState])();
}

void PuzzlePanel::startPointer(s32 panel)
{
    pointerActive = true;
    pointerVisible = true;
    pointerX = panelX[panel];
    pointerY = panelY[panel] + FX32(8);
    pointerTimer = 48;
    pointerStepTimer = 0;
    pointerState = 0;
}

// ---------------------------------------------------------------- the hearts and the turns that are left

void PuzzlePanel::drawHearts()
{
    if (heartsVisible)
        drawPictureOnLower(heartsPictures[hearts], 240, 36, OWN_PALETTE, OWN_PRIORITY);
}

void PuzzlePanel::drawSign()
{
    if (!signVisible)
        return;
    if (signState != SIGN_IN_CORNER) {
        s32 x = signX >> 12;
        s32 y = signY >> 12;
        drawNumber(x, y, solutionLength, ON_BOTH, OWN_PRIORITY, CENTERED, YELLOW_DIGITS);
        s32 one = true;
        if (solutionLength >= 2)
            one = false;
        drawPictureOnBoth(turnsPictures[one], x + 44, y, OWN_PALETTE, OWN_PRIORITY);
        return;
    }
    drawPictureOnLower(turnCountPictures[turnsLeft], signX >> 12, signY >> 12, OWN_PALETTE, OWN_PRIORITY);
}

void PuzzlePanel::resetTurnsLeft()
{
    turnsLeft = solutionLength;
}

void PuzzlePanel::countTurn()
{
    if (turnsLeft != 0)
        turnsLeft--;
}

void PuzzlePanel::hideSign()
{
    signVisible = false;
}

void PuzzlePanel::showSign()
{
    signVisible = true;
}

void PuzzlePanel::updateSignInCorner()
{
}

void PuzzlePanel::updateSignLeave()
{
    signX += signSpeed;
    signSpeed -= FX32(0.25);
    if ((signX >> 12) > -64)
        return;
    signDone++;
    signState = SIGN_IN_CORNER;
    signX = FX32(16);
    signY = FX32(36);
    removeBanners(Banner::ALL_KINDS);
    showPauseHint();
    heartsVisible = true;
    turnsLeft = solutionLength;
    signTimer = 0;
    showPanels();
    Sound::playGameSFX(Sound::SFX_MGS_PNLBACK);
}

void PuzzlePanel::updateSignWait()
{
    if (signTimer != 0) {
        signTimer--;
        if (signTimer < 0)
            signTimer = 0;
        return;
    }
    signSpeed = -FX32(3);
    signState = SIGN_LEAVE;
}

void PuzzlePanel::updateSignComeIn()
{
    signX += signSpeed;
    signSpeed -= FX32(0.25);
    s32 x = 88;
    if (App::region == 'U')
        x = 100;
    if ((signX >> 12) > x)
        return;
    signX = FX32(x);
    signState = SIGN_WAIT;
    signTimer = 128;
}

void PuzzlePanel::updateSignStart()
{
    signX = FX32(272);
    signY = FX32(96);
    signSpeed = -FX32(3);
    signVisible = true;
    signState = SIGN_COME_IN;
}

void PuzzlePanel::updateSign()
{
    if (signActive)
        (this->*signFunctions[signState])();
}

void PuzzlePanel::startSign()
{
    signActive = true;
    signState = SIGN_START;
    turnsLeft = 0;
}

}

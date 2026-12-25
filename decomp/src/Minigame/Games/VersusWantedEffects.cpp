// ov129
#include "Minigame/Games/VersusWanted.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"

// What is around the heads of Wanted!: the points, the darkness with its holes, the time.
namespace Minigame {

#define HALF_HEIGHT (GX_LCD_HEIGHT / 2)
#define SPOTLIGHT_MIDDLE 128            // where both spotlights meet
#define SPOTLIGHT_LEFT (-64)
#define SPOTLIGHT_RIGHT 320
#define MAX_TIME 50

// Another frame of the timer; false when it was over already.
static inline bool countDown(u16& timer)
{
    if (timer == 0)
        return false;
    timer--;
    if ((s16)timer < 0)
        timer = 0;
    return true;
}

const VersusWanted::IndexFunction VersusWanted::circleFunctions[] = {
    &VersusWanted::waitForCircle, &VersusWanted::growCircle, &VersusWanted::stopCircle
};
const VersusWanted::IndexFunction VersusWanted::spotlightFunctions[] = {
    &VersusWanted::updateWaitingLight, &VersusWanted::updateLongShow, &VersusWanted::updateShortShow
};
const VersusWanted::IndexFunction VersusWanted::longShowFunctions[] = {
    &VersusWanted::updateCrossing, &VersusWanted::updateReturn
};

VersusWanted::~VersusWanted()
{
}

VersusWanted::PlusMark::~PlusMark()
{
}

VersusWanted::MinusMark::~MinusMark()
{
}

// ---------------------------------------------------------------- the points

void VersusWanted::MinusMark::draw()
{
    s32 x = position.x >> 12;
    if (player != Net::localAid)
        drawSpriteOnLower(VersusGame::pictures[VersusGame::HAND], x, (target.y - FX32(48)) >> 12, NULL);

    s32 y = position.y >> 12;
    if (y >= 240)
        y = 240;
    x = position.x >> 12;
    if (x >= 240)
        x = 240;
    if (x <= 16)
        x = 16;
    VersusGame::drawPlayerName(player, x, y - 8, ON_BOTH, OWN_PRIORITY);
    drawSpriteOnLower(VersusGame::pictures[VersusGame::RED_MINUS + player], x - 8, y + 8, NULL);
    drawSpriteOnLower(VersusGame::digitPictures[getPlayerDigits(player) + 1], x + 8, y + 8, NULL);
}

void VersusWanted::MinusMark::update()
{
    if (Math::step<s16>(timer, 0, 1)) {
        VersusScoreboard::subtractPlayerScore(player, 1);
        remove();
        used = false;
    }
    Math::lerp(position, target, FX32(0.5), FX32(1));
}

void VersusWanted::MinusMark::setup(Vec2 position_, s16 player_)
{
    position.x = position_.x;
    position.y = position_.y;
    target.x = position.x;
    target.y = position.y;
    target.y += FX32(32);
    player = player_;
    used = true;
    timer = 64;
}

void VersusWanted::PlusMark::draw()
{
    s32 x = position.x >> 12;
    if (player != Net::localAid)
        drawSpriteOnLower(VersusGame::pictures[VersusGame::HAND], x, (target.y + FX32(16)) >> 12, NULL);

    s32 y = position.y >> 12;
    if (y <= 8)
        y = 8;
    x = position.x >> 12;
    if (x >= 248)
        x = 248;
    if (x <= 8)
        x = 8;
    VersusGame::drawPlayerName(player, x, y, ON_BOTH, OWN_PRIORITY);
    drawSpriteOnLower(VersusGame::pictures[VersusGame::RED_PLUS + player], x - 8, y + 16, NULL);
    drawSpriteOnLower(VersusGame::digitPictures[getPlayerDigits(player) + 1], x + 8, y + 16, NULL);
}

void VersusWanted::PlusMark::update()
{
    if (Math::step<s16>(timer, 0, 1)) {
        VersusScoreboard::addPlayerScore(player, 1);
        VersusScoreboard::blinkPlayer(player, 3);
        remove();
        used = false;
    }
    Math::lerp(position, target, FX32(0.5), FX32(1));
}

void VersusWanted::PlusMark::setup(Vec2 position_, s16 player_)
{
    position.x = position_.x;
    position.y = position_.y;
    target.x = position.x;
    target.y = position.y;
    target.y -= FX32(32);
    player = player_;
    used = true;
    timer = 64;
}

// ---------------------------------------------------------------- after a mistake

void VersusWanted::drawPenalties()
{
}

void VersusWanted::updatePenalties()
{
    for (s32 i = 0; i < 4; i++) {
        if (penalties[i].timer != 0)
            penalties[i].timer--;
    }
}

void VersusWanted::startPenalty(s32 x, s32 y, s32 player)
{
    penalties[player].x = x;
    penalties[player].y = y;
    penalties[player].timer = 64;
}

void VersusWanted::clearPenalties()
{
    for (s32 i = 0; i < 4; i++)
        penalties[i].timer = 0;
}

// ---------------------------------------------------------------- the circle at the end of a round

void VersusWanted::postDestroy(BaseReturnState state)
{
    if (state == STATE_SUCCESS && OS_GetIrqFunction(OS_IE_H_BLANK) == onLineInterrupt) {
        BOOL enabled;
        do {
            enabled = REG_IME;
            REG_IME = 0;
        } while (enabled);
        OS_DisableIrqMask(OS_IE_H_BLANK);
        GX_HBlankIntr(false);
        OS_SetIrqFunction(OS_IE_H_BLANK, NULL);
        OS_EnableIrq();
    }
    VersusGame::postDestroy(state);
}

static inline void setLineWindows(const LineWindows* line)
{
    MIi_CpuCopy32(line, (void*)&REG_WIN0H, sizeof(LineWindows));
}

// Prepares the next line.
void VersusWanted::onLineInterrupt()
{
    OS_SetIrqCheckFlag(OS_IE_H_BLANK);
    s32 line = REG_VCOUNT + 1;
    if (line >= GX_LCD_HEIGHT)
        swapLineWindows();
    else if (REG_DISPSTAT & 2)                  // it is the horizontal blank
        setLineWindows(&lineWindows[shownLineWindows][line]);
}

void VersusWanted::swapLineWindows()
{
    shownLineWindows = readyLineWindows;
    setLineWindows(&lineWindows[shownLineWindows][0]);
}

void VersusWanted::drawCircle(s32 index)
{
    s32 buffer = shownLineWindows == 0;
    s32 radius = circles[index].radius >> 12;
    LineWindows* lines = lineWindows[buffer];
    for (s32 i = 0; i < HALF_HEIGHT; i++) {
        if (i >= HALF_HEIGHT - radius) {
            s32 depth = i - HALF_HEIGHT + radius;
            s32 halfWidth = Math::sqrt64(depth * (radius * 2 - depth));
            s32 middle = circles[0].x >> 12;
            s32 left = middle - halfWidth;
            s32 right = middle + halfWidth;
            if (left < 0)
                left = 0;
            if (right >= GX_LCD_WIDTH - 1)
                right = GX_LCD_WIDTH - 1;
            lines[i].left0 = left;
            lines[i].right0 = right;
        } else {
            lines[i].right0 = 0;
            lines[i].left0 = 0;
        }
    }
    for (s32 i = 0; i < HALF_HEIGHT; i++) {
        lines[HALF_HEIGHT + i].left0 = lines[HALF_HEIGHT - 1 - i].left0;
        lines[HALF_HEIGHT + i].right0 = lines[HALF_HEIGHT - 1 - i].right0;
    }
    Game::flushDataCache(lineWindows, sizeof(lineWindows));
    readyLineWindows = buffer;
}

void VersusWanted::stopCircle(s32 index)
{
    circles[index].active = false;
    BOOL enabled = REG_IME;
    REG_IME = 0;
    OS_DisableIrqMask(OS_IE_H_BLANK);
    GX_HBlankIntr(false);
    OS_SetIrqFunction(OS_IE_H_BLANK, NULL);
    if (enabled)
        REG_IME = 1;
    GX_SetVisibleWnd(GX_WND_NONE);
    GXS_SetVisibleWnd(GX_WND_NONE);
    visiblePlanesSub |= GX_PLANE_BG2;
}

void VersusWanted::growCircle(s32 index)
{
    circles[index].radius += FX32(2);
    drawCircle(index);
    if (circles[index].radius >> 12 >= 160) {           // the corners are open too
        circles[index].step++;
        visiblePlanes &= ~GX_PLANE_BG2;
    }
}

void VersusWanted::waitForCircle(s32 index)
{
    circles[index].speed = FX32(1);
}

void VersusWanted::updateCircle()
{
    if (circles[0].active)
        (this->*circleFunctions[circles[0].step])(0);
}

void VersusWanted::startCircle()
{
    circles[0].active = true;
    circles[0].x = FX32(128);
    circles[0].y = FX32(96);
    circles[0].step = Circle::CLOSED;
    circles[0].radius = FX32(64);
    circles[0].speed = FX32(1);
    shownLineWindows = 0;
    drawCircle(0);
    shownLineWindows = 1;
    drawCircle(0);
    shownLineWindows = 0;

    BOOL enabled = REG_IME;
    REG_IME = 0;
    OS_SetIrqFunction(OS_IE_H_BLANK, onLineInterrupt);
    GX_SetVisibleWnd(GX_WND_W0);
    visibleWindows = GX_WND_W0;
    G2_SetWnd0InsidePlane(GX_PLANE_BG3 | GX_PLANE_OBJ, true);
    G2_SetWndOutsidePlane(GX_PLANE_BG2 | GX_PLANE_OBJ, false);
    G2_SetWnd0Position(0, 0, 0, GX_LCD_HEIGHT);
    OS_EnableIrqMask(OS_IE_H_BLANK);
    GX_HBlankIntr(true);
    if (enabled)
        REG_IME = 1;
}

// ---------------------------------------------------------------- more time, as in the game for one player

void VersusWanted::updateTimeBonus()
{
    if (!timeBonus.active)
        return;

    switch (timeBonus.step) {
    case 0:
        timeBonus.y += timeBonus.speed;
        timeBonus.speed -= FX32(0.0625);
        if (timeBonus.timer != 0) {
            timeBonus.timer--;
        } else {
            timeBonus.timer = 64;
            timeBonus.step++;
        }
        break;
    case 1:
        if (timeBonus.timer != 0) {
            timeBonus.timer--;
        } else {
            timeBonus.unk13 = 0;
            timeBonus.step++;
        }
        break;
    default:
        if (timeBonus.seconds == 0) {
            timeBonus.active = false;
            break;
        }
        timeBonus.timer++;
        if (timeBonus.timer < 4)
            break;
        Sound::playGameSFX(Sound::SFX_MGS_TOUCH2);
        timeBonus.timer = 0;
        timeBonus.seconds--;
        timeLeft++;
        if (timeLeft >= MAX_TIME) {
            timeLeft = MAX_TIME;
            secondFrames = 0;
        }
    }
}

// ---------------------------------------------------------------- the spotlights at the beginning of a round

void VersusWanted::drawSpotlights()
{
    for (s32 i = 0; i < SPOTLIGHT_COUNT; i++) {
        if (!spotlights[i].visible)
            continue;
        const GXOamAttr* sprite = spotlightPicture;
        s32 x = spotlights[i].x >> 12;
        s32 y = spotlights[i].y >> 12;
        do {
            GXOamAttr* drawn = drawSpriteOnUpper(sprite, x, y, OWN_PALETTE, 1, FX32(1), 0);
            if (drawn != NULL)
                drawn->mode = GX_OAM_MODE_OBJWND;
        } while ((sprite++)->attr3 != PICTURE_END);
    }
}

void VersusWanted::updateShortShow(s32 index)
{
    Spotlight& light = spotlights[index];
    light.frame++;
    if (light.frame == 26)
        Sound::playGameSFX(Sound::SFX_MGS_SNR1);

    light.x += light.speed;
    s32 x = light.x >> 12;
    if (index == 0) {
        light.speed -= FX32(0.078125);
        if (x < SPOTLIGHT_MIDDLE || light.speed <= 0)
            return;
    } else {
        light.speed += FX32(0.078125);
        if (x > SPOTLIGHT_MIDDLE || light.speed >= 0)
            return;
    }
    light.x = FX32(SPOTLIGHT_MIDDLE);
    light.active = false;
    light.step = 0;
}

void VersusWanted::updateReturn(s32 index)
{
    Spotlight& light = spotlights[index];
    light.frame++;
    if (light.frame == 53)
        Sound::playGameSFX(Sound::SFX_MGS_SNR1);
    if (index == 0 && light.frame <= 53)
        light.soundID = Sound::runSound(light.soundID, Sound::SFX_ARCHIVE, Sound::SFX_MGS_SNRR1, 0);
    if (countDown(light.timer))
        return;

    light.x += light.speed;
    s32 x = light.x >> 12;
    if (index == 0) {
        light.speed += FX32(0.078125);
        if (x > SPOTLIGHT_MIDDLE)
            return;
    } else {
        light.speed -= FX32(0.078125);
        if (x < SPOTLIGHT_MIDDLE)
            return;
    }
    light.x = FX32(SPOTLIGHT_MIDDLE);
    light.active = false;
    light.step = 0;
    removeBanners(Banner::ALL_KINDS);
}

void VersusWanted::updateCrossing(s32 index)
{
    Spotlight& light = spotlights[index];
    light.x += light.speed;
    s32 x = light.x >> 12;
    if (index == 0) {
        light.speed -= FX32(0.0625);
        if (x >= SPOTLIGHT_RIGHT) {
            light.x = FX32(SPOTLIGHT_RIGHT);
            light.step++;
            light.timer = 16;
            light.speed = -FX32(6);
        }
    } else {
        light.speed += FX32(0.0625);
        if (x <= SPOTLIGHT_LEFT) {
            light.x = FX32(SPOTLIGHT_LEFT);
            light.step++;
            light.timer = 16;
            light.speed = FX32(6);
        }
    }
    if (index == 0)
        light.soundID = Sound::runSound(light.soundID, Sound::SFX_ARCHIVE, Sound::SFX_MGS_SNRR1, 0);
}

void VersusWanted::updateLongShow(s32 index)
{
    (this->*longShowFunctions[spotlights[index].step])(index);
}

void VersusWanted::updateWaitingLight(s32 index)
{
    static const s32 startX[SPOTLIGHT_COUNT] = { SPOTLIGHT_LEFT, SPOTLIGHT_RIGHT };

    Spotlight& light = spotlights[index];
    if (countDown(light.timer))
        return;

    G2_SetWndOBJInsidePlane(GX_PLANE_BG3 | GX_PLANE_OBJ, true);
    G2_SetWndOutsidePlane(GX_PLANE_BG2 | GX_PLANE_OBJ, false);
    GX_SetVisibleWnd(GX_WND_OBJ);
    visibleWindows = GX_WND_OBJ;
    light.x = startX[index] << 12;
    light.y = FX32(96);
    light.visible = true;
    light.kind = Spotlight::LONG_SHOW;
    if (index == 0)
        light.speed = FX32(8);
    else
        light.speed = -FX32(8);
    if (getRoundInGroup() != 0) {
        light.kind = Spotlight::SHORT_SHOW;
        if (index == 0)
            light.speed = FX32(7);
        else
            light.speed = -FX32(7);
    }
    light.soundID = 0;
}

bool VersusWanted::updateSpotlights()
{
    s32 activeCount = 0;
    for (s32 i = 0; i < SPOTLIGHT_COUNT; i++) {
        if (spotlights[i].active) {
            (this->*spotlightFunctions[spotlights[i].kind])(i);
            activeCount++;
        }
    }
    return activeCount == 0;
}

void VersusWanted::startSpotlights()
{
    for (s32 i = 0; i < SPOTLIGHT_COUNT; i++) {
        spotlights[i].active = true;
        spotlights[i].kind = Spotlight::NOT_YET;
        spotlights[i].timer = 0;
        spotlights[i].frame = 0;
        spotlights[i].visible = false;
        spotlights[i].step = 0;
    }
}

// ---------------------------------------------------------------- the time

void VersusWanted::drawTime()
{
    if (state < PLAYING)
        return;
    drawSpriteOnUpper(pictures[TIME], 128, 16, NULL);
    drawLargeNumber(128, 40, timeLeft, ON_UPPER, 0, FX32(0.5), 0, YELLOW_DIGITS);
}

void VersusWanted::updateTime()
{
    if (timeLeft != 0) {
        secondFrames++;
        if (secondFrames < 60)
            return;
        secondFrames = 0;
        timeLeft--;
        if ((s16)timeLeft <= 0)
            timeLeft = 0;

        s16 seconds = timeLeft;
        if (seconds > 10)
            return;
        if (seconds > 6)
            Sound::playGameSFX(Sound::SFX_VS_COUNT_B2);
        else if (seconds > 3)
            Sound::playGameSFX(Sound::SFX_VS_COUNT_B1);
        else if (seconds > 0)
            Sound::playGameSFX(Sound::SFX_VS_COUNT_B0);
        return;
    }

    Sound::lowerMusic();
    Sound::playGameSFX(Sound::SFX_VS_TIMEUP_B);
    Sound::playGameSFX(Sound::SFX_MGT_LUIGI_TIMEUP_DL_M + wantedFace * 8);
    Sound::playSFX(Sound::SFX_SYS_BUZZER);
    endRound(false);
}

// ---------------------------------------------------------------- the rest of the sprites

void VersusWanted::drawHeads()
{
    if (state == WAITING)
        return;
    for (s32 i = 0; i < MAX_HEADS; i++) {
        if (headVisible[i] == true)
            drawPictureOnLower(wantedHeadPictures[faces[i]], headX[i] >> 12, headY[i] >> 12, OWN_PALETTE, 0);
    }
}

void VersusWanted::updateFallingThings()
{
    for (s32 i = 0; i < 16; i++) {
        FallingThing& thing = fallingThings[i];
        if (!thing.active)
            continue;
        if (thing.step == 0) {
            if (countDown(thing.timer)) {
                thing.y += thing.speed;
                thing.speed += FX32(0.0625);
            } else {
                thing.timer = 64;
                thing.step++;
            }
        } else if (!countDown(thing.timer)) {
            thing.timer = 0;
            thing.active = false;
            thing.unk11 = 0;
        }
    }
}

void VersusWanted::drawTarget()
{
    if (targetShown)
        drawSpriteOnLower(wantedHeadPictures[wantedFace], targetX, targetY, NULL);
}

}
